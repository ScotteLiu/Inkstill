#pragma once

#include <cstddef>

namespace inkstill::performance {

inline constexpr int coldStartMilliseconds = 900;
inline constexpr int warmStartMilliseconds = 500;
inline constexpr int idleWorkingSetMegabytes = 90;
inline constexpr double idleCpuPercent = 0.5;
inline constexpr int keystrokeMedianMilliseconds = 16;
inline constexpr int keystrokeP99Milliseconds = 32;
inline constexpr int animationFrameMilliseconds = 16;
inline constexpr int oneMegabyteOpenMilliseconds = 100;
inline constexpr int tenMegabyteOpenMilliseconds = 500;
inline constexpr int indexedSearchMilliseconds = 200;
inline constexpr std::size_t maximumDocumentBytes = 80U * 1024U * 1024U;

} // namespace inkstill::performance
