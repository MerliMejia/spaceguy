#include "finiteStateMachine.h"

namespace FSM {
void Machine::run() {
  if (currentState != nullptr) {
    if (currentState->onEnter && !hasEnteredCurrentState) {
      currentState->onEnter();
      hasEnteredCurrentState = true;
    }

    if (currentState->onUpdate) {
      currentState->onUpdate();
    }

    for (auto &transition : currentState->transitions) {
      if (transition.conditions()) {
        hasEnteredCurrentState = false;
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
