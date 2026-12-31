#pragma once

namespace esjoy {
constexpr unsigned kReportCapacity = 24;
}

// Set these in the build flags for every translation unit, including the library.
#ifndef ES_JOY_CALIBRATION
#define ES_JOY_CALIBRATION 1
#endif
#ifndef ES_JOY_MINI
#define ES_JOY_MINI 1
#endif
#ifndef ES_JOY_PS4
#define ES_JOY_PS4 1
#endif
#ifndef ES_JOY_TCQI
#define ES_JOY_TCQI 1
#endif
#ifndef ES_JOY_TOUCH
#define ES_JOY_TOUCH ES_JOY_PS4
#endif
#ifndef ES_JOY_MOTION
#define ES_JOY_MOTION ES_JOY_PS4
#endif
#ifndef ES_JOY_BATTERY
#define ES_JOY_BATTERY ES_JOY_PS4
#endif
#ifndef ES_JOY_MICROPHONE
#define ES_JOY_MICROPHONE ES_JOY_PS4
#endif
#ifndef ES_JOY_RGB
#define ES_JOY_RGB ES_JOY_PS4
#endif

#ifndef ES_JOY_VIBRATION
#define ES_JOY_VIBRATION ES_JOY_PS4
#endif
#ifndef ES_JOY_TONE
#define ES_JOY_TONE ES_JOY_PS4
#endif
#define ES_JOY_PS4_OUTPUTS (ES_JOY_PS4 && (ES_JOY_RGB || ES_JOY_VIBRATION || ES_JOY_TONE || ES_JOY_MICROPHONE))

// Accept existing CP15 build configurations during migration.
#if defined(ES_JOY_CONTROLES) && defined(ES_JOY_PLAYERS) && ES_JOY_CONTROLES != ES_JOY_PLAYERS
#error "Conflicting player counts. Set ES_JOY_PLAYERS only."
#endif
#ifndef ES_JOY_PLAYERS
#ifdef ES_JOY_CONTROLES
#define ES_JOY_PLAYERS ES_JOY_CONTROLES
#else
#define ES_JOY_PLAYERS 1
#endif
#endif
#if ES_JOY_PLAYERS < 1 || ES_JOY_PLAYERS > 4
#error "Set ES_JOY_PLAYERS to a value between 1 and 4."
#endif
