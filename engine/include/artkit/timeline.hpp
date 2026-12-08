#pragma once

#include <algorithm>

namespace artkit {

class Timeline {
public:
    explicit Timeline(double duration = 20.0, bool loop = true, bool playing = true)
        : m_duration(duration), loop(loop), playing(playing) {}

    void update(double wallDelta) {
        m_justLooped = false;
        if (!playing || m_duration <= 0.0) {
            return;
        }
        m_time += wallDelta * static_cast<double>(speed);
        if (m_time >= m_duration) {
            if (loop) {
                m_time = std::fmod(m_time, m_duration);
                m_justLooped = true;
            } else {
                m_time = m_duration;
                playing = false;
            }
        }
    }

    void setTime(double seconds) {
        if (m_duration <= 0.0) {
            m_time = 0.0;
            return;
        }
        m_time = std::clamp(seconds, 0.0, m_duration);
    }

    void reset() {
        m_time = 0.0;
        m_justLooped = false;
    }

    double time() const { return m_time; }
    double duration() const { return m_duration; }

    void setDuration(double seconds) {
        m_duration = std::max(0.0, seconds);
        if (m_time > m_duration) {
            m_time = m_duration;
        }
    }

    float normalized() const {
        return m_duration > 0.0 ? static_cast<float>(m_time / m_duration) : 0.0f;
    }

    bool justLooped() const { return m_justLooped; }

    bool loop = true;
    bool playing = true;
    float speed = 1.0f;

private:
    double m_time = 0.0;
    double m_duration = 20.0;
    bool m_justLooped = false;
};

} // namespace artkit
