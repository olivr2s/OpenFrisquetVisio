#pragma once

#include <stdint.h>

namespace Z1Fix {

// Les observations établissent la minute, sans donner la seconde de mise à jour.
// Laisser passer les lectures officielles et attendre la seconde moitié de la minute.
constexpr uint32_t firstSecond = 30;
constexpr uint32_t lastSecond = 55; // borne exclue
constexpr uint32_t startDeadline = lastSecond - 2;
constexpr uint32_t staleAfterMs = 15 * 60 * 1000UL;
constexpr uint32_t firmwareRetryMs = 10 * 60 * 1000UL;
constexpr uint32_t clockRewindSeconds = 60;
constexpr uint32_t departureIntervalMs = 240000UL;
constexpr uint32_t cdcIntervalMs = 90000UL;
constexpr uint16_t departureFirst = 0x79E2;
constexpr uint16_t departureSecond = 0x79FE;
constexpr uint16_t cdcDirect = 0xA05E;
constexpr uint16_t cdcBlock = 0x79FD;
constexpr uint16_t firmwareAddress = 0x7541;

inline uint32_t slot(uint32_t seconds) {
    return seconds - seconds % 60;
}

inline bool withinSlot(uint32_t seconds, uint32_t expectedSlot) {
    return slot(seconds) == expectedSlot
        && seconds % 60 >= firstSecond && seconds % 60 < lastSecond;
}

inline uint16_t departureAddress(uint32_t seconds) {
    switch ((seconds / 60) % 10) {
        case 3: return departureFirst;
        case 8: return departureSecond;
        default: return 0;
    }
}

struct Sample {
    uint32_t lastSlot = 0;
    uint32_t updatedMs = 0;
    uint32_t lastWarningMs = 0;
    bool hasValue = false;
    bool warned = false;

    bool canAccept(uint32_t sampleSlot, uint32_t uptime, uint32_t minimumIntervalMs) const {
        return sampleSlot > lastSlot && (!hasValue || uptime - updatedMs >= minimumIntervalMs);
    }

    bool accept(uint32_t sampleSlot, uint32_t uptime, uint32_t minimumIntervalMs) {
        if (!canAccept(sampleSlot, uptime, minimumIntervalMs)) return false;
        lastSlot = sampleSlot;
        updatedMs = uptime;
        hasValue = true;
        warned = false;
        return true;
    }

    bool stale(uint32_t uptime, uint32_t enabledMs) {
        const uint32_t age = uptime - (hasValue ? updatedMs : enabledMs);
        if (age < staleAfterMs || (warned && uptime - lastWarningMs < staleAfterMs))
            return false;
        lastWarningMs = uptime;
        warned = true;
        return true;
    }
};

} // namespace Z1Fix
