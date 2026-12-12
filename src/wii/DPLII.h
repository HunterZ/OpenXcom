#pragma once
/*
 * Dolby ProLogic II compatible surround encoding for the Wii port.
 *
 * When the Wii's sound output is set to "Surround" (CONF_SOUND_SURROUND),
 * this module registers a Mix_RegisterEffect callback that matrix-encodes
 * the 2-channel stereo output into a DPLII-compatible signal. DPLII-capable
 * receivers decode this into true 5.1 surround.
 *
 * When the Wii's sound output is set to "Stereo" or "Mono", the original
 * Mix_SetPosition() panning logic is used unchanged.
 */
#ifdef __wii__
#include <SDL_mixer.h>

/// Initialize the DPLII effect system.
///
/// Queries Wii system sound setting.
///
/// @return 1 if DPLII is active, 0 otherwise.
int DPLII_Init();

/// Returns whether DPLII effect system is active.
///
/// @return @c 1 if DPLII encoding is active, else @c 0 .
int DPLII_IsActive(void);

/// Set position and distance for a channel (call from main thread).
///
/// Registers the DPLII effect callback on the channel if not already active.
///
/// Channel number must be in the range 0-15. Angle must be 0-359 degrees, and
///  is interpreted as follows:
///  -   0 = front/north
///  -  90 = right
///  - 180 = rear/south
///  - 270 = left
///
/// Distance must be 0-255, where 0 is close and 255 is far.
///
/// @param channel Channel number
/// @param angle Angle of sound
/// @param distance 
///
/// @return @c 1 on success, @c 0 on failure.
int DPLII_SetPosition(int channel, int angle, int distance);

/// Cleanup: unregister all active effects (call before @c Mix_CloseAudio ).
void DPLII_Deinit();

#endif // __wii__
