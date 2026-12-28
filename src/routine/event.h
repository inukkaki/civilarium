#ifndef CIVILARIUM_ROUTINE_EVENT_H_
#define CIVILARIUM_ROUTINE_EVENT_H_

#include "interface/keyboard.h"
#include "interface/mouse.h"

namespace civilarium::routine::event {

namespace impl {

namespace kbd = civilarium::interface::keyboard;
namespace mouse = civilarium::interface::mouse;

}  // namespace impl

bool HandleEvents(impl::kbd::Keyboard& kbd, impl::mouse::Mouse& mouse);

}  // namespace civilarium::routine::event

#endif  // CIVILARIUM_ROUTINE_EVENT_H_
