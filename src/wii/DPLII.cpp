// Dolby ProLogic II compatible surround encoding for the Wii port.
//
// When the Wii's sound output is set to "Surround" (CONF_SOUND_SURROUND), this
//  module registers a Mix_RegisterEffect callback with SDL-mixer that
//  matrix-encodes the 2-channel stereo output into a signal that DPLII-capable
//  receivers can decode into 5.1 surround.
//
// When the Wii's sound output is set to "Stereo" or "Mono", the original
//  Mix_SetPosition() panning logic is used unchanged.
//
// NOTE: Certified DPLII encoders apply a 90° Hilbert phase shift to the
//  surround channels before matrix summation. This is omitted here for CPU
//  constraints on bare-metal Wii and because our source is a single panned mono
//  signal (not separate L/C/R/Ls/Rs channels). The gain-only matrix still
//  sprovides effective directional cues for DPLII decoders.

#ifdef __wii__

#include "DPLII.h"
#include <array>
#include <cmath>
#include <gctypes.h>
#include <ogc/conf.h>

namespace
{
constexpr std::size_t MAX_DPLII_CHANNELS{16};

// Lower bound on volume: distant sounds never quieter than 25%.
// Tune this constant based on in-game testing.
constexpr float DPLII_MIN_VOLUME{0.25f};

// State for a single channel.
//
// The effect callback (running in SDL audio thread) reads these fields.
struct DPLIIPosition
{
	// source angle in radians
	volatile float angleRad    {0.0};
	// 0.0 (close) to 1.0 (far)
	volatile float distanceVol {0.0};
	// 1 if effect is registered on this channel
	volatile bool  inUse       {false};
};

// State for all channels.
std::array<DPLIIPosition, MAX_DPLII_CHANNELS> positions{};

// Whether ProLogic II encoding is active.
bool dpliiActive{false};

// DPLII matrix coefficients
//
// center mix
constexpr float kCenter {0.7079f};
// primary surround (same-side speaker)
constexpr float kPrimary{0.8710f};
// cross surround (opposite-side speaker)
constexpr float kCross  {0.4898f};
// global scaling factor
//
// 0.3258f would prevent any possibility of clipping, but we're generally just
//  processing a single monophonic sound with limiting applied, so it's better
//  to err on the side of volume preservation
constexpr float kScale  {1.0000f};

/// Return value clamped between extremes (inclusive).
template <typename T>
constexpr const T clamp(const T v, const T lo, const T hi)
{
	return (v < lo) ? lo : (v > hi) ? hi : v;
}

/// Return cosine of value clamped to [0.0, 1.0].
constexpr float GetWeight(const float angle)
{
	return clamp(std::cos(angle), 0.0f, 1.0f);
}

// The effect callback - runs in the SDL audio thread (LWP context).
//
// Applies the DPLII matrix to each stereo frame of the audio buffer.
void DPLII_Effect(int chan, void *stream, int len, void *udata)
{
	auto* pos(reinterpret_cast<DPLIIPosition*>(udata));
	auto* buffer(reinterpret_cast<Sint16*>(stream));
	if (!udata || !pos || !buffer) return;
	// len is the buffer size in bytes, and each sample is 2 bytes
	const auto samples(len / 2);

	// Precompute pan weights once per callback invocation.
	//
	// Speaker positions in our angle convention (0°=front/north, 90°=right,
	//  180°=rear/south, 270°=left):
	// - Front Left  at 315°
	// - Front Right at 45°
	// - Rear  Left  at 225°
	// - Rear  Right at 135°
	//
	// Pan weight for speaker at angle φ: cos(θ - φ), clamped to [0, 1]. This
	//  gives maximum weight when the source aligns with the speaker, and zero (or
	//  negative) when the source is behind the speaker's axis.
	const auto angle(pos->angleRad);
	const auto wFR(GetWeight(angle -    M_PI/4));  // cos(θ -  45°)
	const auto wRR(GetWeight(angle - (3*M_PI/4))); // cos(θ - 135°)
	const auto wRL(GetWeight(angle - (5*M_PI/4))); // cos(θ - 225°)
	const auto wFL(GetWeight(angle - (7*M_PI/4))); // cos(θ - 315°)
	const auto wFC(std::min(wFL, wFR));            // center component

	// Distance attenuation with floor
	// volume = 1.0 at distance 0, = DPLII_MIN_VOLUME at distance 255
	const auto volume(
		DPLII_MIN_VOLUME + (1.0f - DPLII_MIN_VOLUME) * (1.0f - pos->distanceVol));

	// Adjust every stereo sample in the buffer.
	for (int i{0}; i < samples; i += 2)
	{
		// Use only the left input; this should be a mono sample (both channels
		//  equal) anyway.
		auto* sampleL(&buffer[i]);
		auto* sampleR(sampleL + 1);
		const auto src(*sampleL);

		// Apply matrix calculations.
		auto leftOut(
			(src * wFL)
			+ (src * kCenter  * wFC)
			- (src * kPrimary * wRL)
			- (src * kCross   * wRR));
		auto rightOut(
			(src * wFR)
			+ (src * kCenter  * wFC)
			+ (src * kCross   * wRL)
			+ (src * kPrimary * wRR));

		// Apply distance attenuation and global scaling correction, then clamp to
		//  16-bit range.
		leftOut  = clamp(leftOut  * volume * kScale, -32768.0f, 32767.0f);
		rightOut = clamp(rightOut * volume * kScale, -32768.0f, 32767.0f);

		// Write adjusted left and right samples back to buffer.
		*sampleL = static_cast<Sint16>(leftOut);
		*sampleR = static_cast<Sint16>(rightOut);
	}
}

// Done callback - called when a sound on a channel finishes.
//
// Unregisters the DPLII effect to free the per-channel state.
void DPLII_Done(int chan, void *udata)
{
	auto* pos{reinterpret_cast<DPLIIPosition*>(udata)};
	if (!udata || !pos) return;
	pos->inUse = false;
}
}

int DPLII_Init()
{
	// Reset position state
	positions = {};

	// Query the Wii's sound output mode from System Settings
	dpliiActive = (CONF_SOUND_SURROUND == CONF_GetSoundMode());

	return dpliiActive;
}

int DPLII_IsActive(void)
{
	return dpliiActive;
}

int DPLII_SetPosition(int channel, int angle, int distance)
{
	if (channel < 0 || channel >= MAX_DPLII_CHANNELS) return 0;

	auto& pos(positions[channel]);

	// Convert angle to radians
	pos.angleRad = static_cast<float>(angle) * (M_PI / 180.0f);

	// Normalize distance to 0.0-1.0 range
	pos.distanceVol = static_cast<float>(distance) / 255.0f;

	// Register the effect callback if not already active on this channel
	if (pos.inUse) return 1;
	pos.inUse = Mix_RegisterEffect(channel, DPLII_Effect, DPLII_Done, &pos);
	return pos.inUse;
}

void DPLII_Deinit()
{
	for (int i{0}; i < positions.size(); ++i)
	{
		auto& inUse(positions[i].inUse);
		if (!inUse) continue;
		Mix_UnregisterEffect(i, DPLII_Effect);
		inUse = false;
	}
	dpliiActive = false;
}

#endif // __wii__
