#ifndef CIVILARIUM_SYSTEM_CONFIG_H_
#define CIVILARIUM_SYSTEM_CONFIG_H_

namespace civilarium::system::config {

inline constexpr char kTitle[] = "Civilarium";

inline constexpr float kDefaultWindowScale = 1.0f;

inline constexpr int kWindowWidth = 1026 + 250;  // DEBUG
inline constexpr int kWindowHeight = 514 + 250;  // DEBUG

float GetWindowScale();
void SetWindowScale(float window_scale);

inline constexpr int kDefaultFrameRate = 60;  // s-1

int GetFrameRate();
void SetFrameRate(int frame_rate);

}  // namespace civilarium::system::config

#endif  // CIVILARIUM_SYSTEM_CONFIG_H_
