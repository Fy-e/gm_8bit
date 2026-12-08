#pragma once
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

struct Biquad {
	float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

	void lowpass(float fs, float f0, float q) {
		float w = 2.0f * 3.14159265f * f0 / fs, c = cosf(w), al = sinf(w) / (2.0f * q), a0 = 1.0f + al;
		b0 = (1.0f - c) * 0.5f / a0; b1 = (1.0f - c) / a0; b2 = b0;
		a1 = -2.0f * c / a0; a2 = (1.0f - al) / a0;
	}

	void highpass(float fs, float f0, float q) {
		float w = 2.0f * 3.14159265f * f0 / fs, c = cosf(w), al = sinf(w) / (2.0f * q), a0 = 1.0f + al;
		b0 = (1.0f + c) * 0.5f / a0; b1 = -(1.0f + c) / a0; b2 = b0;
		a1 = -2.0f * c / a0; a2 = (1.0f - al) / a0;
	}

	float run(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

struct FxProfile {
	float hp, lp;
	float drive;
	float ringHz, ringMix;
	float noise;
	float gain;
};

static const FxProfile PROFILE_GO      = { 350.0f, 3200.0f, 1.8f, 0.0f,   0.0f,  0.004f, 0.95f };
static const FxProfile PROFILE_COMBINE = { 250.0f, 2600.0f, 3.0f, 70.0f,  0.25f, 0.006f, 0.9f };

struct VoiceFxState {
	Biquad hp1, hp2, lp1, lp2;
	float phase = 0.0f;
	const FxProfile* prof = nullptr;
	float sr = 0.0f;

	void configure(const FxProfile* p, float sampleRate) {
		prof = p; sr = sampleRate; phase = 0.0f;
		hp1 = Biquad(); hp2 = Biquad(); lp1 = Biquad(); lp2 = Biquad();
		hp1.highpass(sr, p->hp, 0.707f); hp2.highpass(sr, p->hp, 0.707f);
		lp1.lowpass(sr, p->lp, 0.707f);  lp2.lowpass(sr, p->lp, 0.707f);
	}

	void process(int16_t* buf, size_t n) {
		if (!prof) return;
		const float norm = tanhf(prof->drive);
		const float inc = 2.0f * 3.14159265f * prof->ringHz / sr;
		for (size_t i = 0; i < n; i++) {
			float x = buf[i] / 32768.0f;
			x = hp2.run(hp1.run(x));
			x = lp2.run(lp1.run(x));
			x = tanhf(x * prof->drive) / norm;
			if (prof->ringMix > 0.0f) {
				x = x * (1.0f - prof->ringMix) + x * sinf(phase) * prof->ringMix;
				phase += inc;
				if (phase > 6.2831853f) phase -= 6.2831853f;
			}
			x += prof->noise * ((rand() / (float)RAND_MAX) * 2.0f - 1.0f);
			x *= prof->gain;
			x = std::max(-1.0f, std::min(1.0f, x));
			buf[i] = (int16_t)(x * 32767.0f);
		}
	}
};

inline std::vector<int16_t> MakeClick(float sr, float ms = 18.0f, float level = 0.35f) {
	size_t n = (size_t)(sr * ms / 1000.0f);
	std::vector<int16_t> out(n);
	Biquad bp_hp, bp_lp;
	bp_hp.highpass(sr, 800.0f, 0.707f);
	bp_lp.lowpass(sr, 3000.0f, 0.707f);
	for (size_t i = 0; i < n; i++) {
		float env = expf(-6.0f * i / (float)n);
		float x = ((rand() / (float)RAND_MAX) * 2.0f - 1.0f) * env * level;
		x = bp_lp.run(bp_hp.run(x));
		out[i] = (int16_t)(std::max(-1.0f, std::min(1.0f, x)) * 32767.0f);
	}
	return out;
}
