#pragma once

#include "ofMain.h"
#include <string>
#include <vector>

struct MaterialPreset {
	std::string name;
	ofFloatColor ambient;
	ofFloatColor diffuse;
	ofFloatColor specular;
	ofFloatColor emissive;
	float shininess;
	bool pbr = false;
	float metallic = 0.0f;
	float roughness = 0.5f;
};

namespace materialLibrary {

	constexpr int defaultIndex = 0;

	inline const std::vector<MaterialPreset> & presets() {
		static const std::vector<MaterialPreset> list = {
			{ "par defaut", { 0.2f, 0.2f, 0.2f }, { 0.8f, 0.8f, 0.8f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.2f },
			{ "or", { 0.30f, 0.22f, 0.06f }, { 0.45f, 0.33f, 0.08f }, { 1.0f, 0.86f, 0.45f }, { 0.04f, 0.03f, 0.0f }, 110.0f },
			{ "argent", { 0.22f, 0.22f, 0.24f }, { 0.32f, 0.32f, 0.34f }, { 1.0f, 1.0f, 1.0f }, { 0.03f, 0.03f, 0.035f }, 140.0f },
			{ "cuivre", { 0.26f, 0.11f, 0.05f }, { 0.48f, 0.19f, 0.08f }, { 1.0f, 0.62f, 0.45f }, { 0.03f, 0.01f, 0.0f }, 90.0f },
			{ "emeraude", { 0.0215f, 0.1745f, 0.0215f }, { 0.07568f, 0.61424f, 0.07568f }, { 0.633f, 0.727811f, 0.633f }, { 0.0f, 0.0f, 0.0f }, 76.8f },
			{ "rubis", { 0.1745f, 0.01175f, 0.01175f }, { 0.61424f, 0.04136f, 0.04136f }, { 0.727811f, 0.626959f, 0.626959f }, { 0.0f, 0.0f, 0.0f }, 76.8f },
			{ "caoutchouc noir", { 0.03f, 0.03f, 0.03f }, { 0.06f, 0.06f, 0.06f }, { 0.12f, 0.12f, 0.12f }, { 0.0f, 0.0f, 0.0f }, 6.0f },
			{ "plastique blanc", { 0.45f, 0.45f, 0.45f }, { 0.92f, 0.92f, 0.92f }, { 0.45f, 0.45f, 0.45f }, { 0.12f, 0.12f, 0.12f }, 40.0f },
			{ "neon", { 0.0f, 0.0f, 0.0f }, { 0.1f, 0.1f, 0.1f }, { 0.2f, 0.2f, 0.2f }, { 0.1f, 0.9f, 1.0f }, 8.0f },
			{ "chrome (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.95f, 0.95f, 0.95f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 1.0f, 0.05f },
			{ "or brosse (pbr)", { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.78f, 0.34f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 1.0f, 0.35f },
			{ "cuivre mat (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.97f, 0.74f, 0.62f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 1.0f, 0.7f },
			{ "ceramique (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.9f, 0.9f, 0.88f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 0.0f, 0.15f },
			{ "verre", { 0.04f, 0.05f, 0.06f }, { 0.85f, 0.92f, 0.95f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 96.0f },
			{ "eau", { 0.05f, 0.12f, 0.16f }, { 0.55f, 0.82f, 0.95f }, { 0.85f, 0.95f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 80.0f }
		};
		return list;
	}

	inline int count() {
		return static_cast<int>(presets().size());
	}

	inline const MaterialPreset & get(int index) {
		return presets()[std::clamp(index, 0, count() - 1)];
	}

	inline bool & enabled() {
		static bool value = true;
		return value;
	}

	inline bool isCustom(int index) {
		return enabled() && index > defaultIndex && index < count();
	}

	// Index of refraction for ray-traced refraction; 0 = opaque in the ray tracer.
	inline float refractiveIndex(int index) {
		if (!isCustom(index)) {
			return 0.0f;
		}
		const std::string & name = get(index).name;
		if (name == "verre") {
			return 1.5f;
		}
		if (name == "eau") {
			return 1.33f;
		}
		return 0.0f;
	}

	inline void apply(ofMaterial & material, const MaterialPreset & preset) {
		material.setDiffuseColor(preset.diffuse);
		material.setEmissiveColor(preset.emissive);
		if (preset.pbr) {
			material.setMetallic(preset.metallic);
			material.setRoughness(preset.roughness);
			material.setReflectance(0.5f);
		} else {
			material.setAmbientColor(preset.ambient);
			material.setSpecularColor(preset.specular);
			material.setShininess(preset.shininess);
		}
		material.setPBR(preset.pbr);
	}
}
