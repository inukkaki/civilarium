#ifndef CIVILARIUM_ROUTINE_EVENT_H_
#define CIVILARIUM_ROUTINE_EVENT_H_

#include "interface/keyboard.h"

namespace civilarium::routine::event {

namespace impl {

namespace kbd = civilarium::interface::keyboard;

}  // namespace impl

bool HandleEvents(impl::kbd::Keyboard& kbd);

}  // namespace civilarium::routine::event

#endif  // CIVILARIUM_ROUTINE_EVENT_H_
