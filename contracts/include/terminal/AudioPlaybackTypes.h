/**
 * 文件用途：规定怎样提出一次声音播放请求，以及怎样描述播放进度。
 * 举个例子：例如请求播放某个声音素材，附上优先级、去重标记和最晚播放时间。
 * 谁来使用：事件播报模块提出AudioPlaybackRequest，音频模块返回排队、播放中、结束或失败等结果。
 * 开发时注意：这里不播放声音；clipId对应哪个文件、哪些声音能打断其他声音，由音频模块实现。
 */
#pragma once

#include "FieldValidityTypes.h"
#include <string>

namespace terminal {
struct AudioPlaybackRequest {
    RequestId requestId;
    std::string clipId;
    std::uint8_t priority = 0;
    std::string deduplicationKey;
    std::optional<MonotonicTimePoint> deadline;
};
enum class AudioPlaybackState { Queued, Playing, Finished, Cancelled, Failed };
struct AudioPlaybackUpdate {
    RequestId requestId;
    AudioPlaybackState state = AudioPlaybackState::Queued;
    std::optional<Error> error;
};
}
