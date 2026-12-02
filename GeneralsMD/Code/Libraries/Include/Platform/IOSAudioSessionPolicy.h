// The iOS audio session's permission arithmetic, kept apart from AVFoundation and the atomics so a
// host test can exercise it. IOSAudioSession.mm owns the observers and the atomic storage; this
// header owns the epoch/bit layout that decides whether the audio device may start or resume.
#pragma once

namespace IOSAudioSessionPolicy {

// A permission value holds an epoch in the upper bits and the resume grant in bit 0. An
// interruption status holds the same epoch with a two-bit state. A notification may only change a
// value while its epoch still matches, so a callback from an older watch cannot grant or clear
// permission for a newer one.
constexpr unsigned long long EPOCH_MASK = ~3ULL;
constexpr unsigned long long RESUME = 1ULL;
constexpr unsigned long long INTERRUPTED = 1ULL;
constexpr unsigned long long ENDED_WITHOUT_RESUME = 2ULL;

inline unsigned long long nextEpoch(unsigned long long current)
{
    return (current + 4) & EPOCH_MASK;
}

inline bool sameEpoch(unsigned long long value, unsigned long long epoch)
{
    return (value & EPOCH_MASK) == epoch;
}

inline bool canResume(bool watching, unsigned long long permission, bool foreground)
{
    return watching && (permission & RESUME) != 0 && foreground;
}

// A cold start is not an interruption: the app may start audio before any interruption
// notification arrives. Grant the bit when watching begins, or the recovery worker's
// Healthy/!CanResume check stops the device AIL_quick_startup just started while it waits for an
// interruption that will never come.
inline unsigned long long watchingPermission(unsigned long long epoch)
{
    return epoch | RESUME;
}

// A begin event never grants permission, whatever options it carries; only an end that says
// ShouldResume does.
inline unsigned long long interruptionPermission(unsigned long long epoch, bool began, bool shouldResume)
{
    return epoch | ((!began && shouldResume) ? RESUME : 0ULL);
}

inline unsigned long long interruptionStatus(unsigned long long epoch, bool began, bool shouldResume)
{
    return epoch | (began ? INTERRUPTED : (shouldResume ? 0ULL : ENDED_WITHOUT_RESUME));
}

inline unsigned long long mediaServicesLost(unsigned long long epoch)
{
    return epoch;
}

// A reset may resume only when no interruption is pending.
inline bool mediaServicesResetAllowsResume(unsigned long long epoch, unsigned long long interruption)
{
    return interruption == epoch;
}

inline unsigned long long mediaServicesResetPermission(unsigned long long epoch, bool allowed)
{
    return epoch | (allowed ? RESUME : 0ULL);
}

} // namespace IOSAudioSessionPolicy
