#pragma once

#include "ofMain.h"
#include <string>
#include <vector>
#include <memory>
#include <algorithm>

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
	std::string textureFolder;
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
			{ "eau", { 0.05f, 0.12f, 0.16f }, { 0.55f, 0.82f, 0.95f }, { 0.85f, 0.95f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 80.0f },
			{ "asphalte (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.52f, 0.51f, 0.49f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 0.0f, 1.0f, "materials/asphalt_04" },
			{ "herbe (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.43f, 0.38f, 0.24f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 0.0f, 1.0f, "materials/grass_ground" },
			{ "planches de chene (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.64f, 0.46f, 0.33f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 0.0f, 1.0f, "materials/oak_wood_planks" },
			{ "brique rouge (pbr)", { 0.0f, 0.0f, 0.0f }, { 0.56f, 0.40f, 0.32f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, true, 0.0f, 1.0f, "materials/red_brick" }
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

	constexpr float displacementStrength = 0.001f;
	constexpr float normalMapMix = 0.6f;

	inline void loadPbrTexture(ofMaterial & material, ofMaterialTextureType type, const std::string & path) {
		if (!ofFile::doesFileExist(path)) {
			ofLogWarning("materialLibrary") << "texture manquante : " << path;
			return;
		}
		if (!material.loadTexture(type, path, true, false)) return;
		std::shared_ptr<ofTexture> texture = material.getLoadedTexture(type);
		if (!texture) return;
		texture->generateMipmap();
		texture->setTextureMinMagFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
		texture->setTextureWrap(GL_REPEAT, GL_REPEAT);
	}

	inline ofMaterial & material(int index) {
		static std::vector<std::unique_ptr<ofMaterial>> cache;
		const int i = std::clamp(index, 0, count() - 1);
		if (cache.size() < presets().size()) cache.resize(presets().size());

		if (!cache[i]) {
			cache[i] = std::make_unique<ofMaterial>();
			ofMaterial & m = *cache[i];
			const MaterialPreset & preset = get(i);
			apply(m, preset);

			if (!preset.textureFolder.empty()) {
				const std::string & folder = preset.textureFolder;
				loadPbrTexture(m, OF_MATERIAL_TEXTURE_DIFFUSE, folder + "/diff.jpg");
				loadPbrTexture(m, OF_MATERIAL_TEXTURE_NORMAL, folder + "/nor_gl.png");
				loadPbrTexture(m, OF_MATERIAL_TEXTURE_ROUGHNESS, folder + "/rough.jpg");
				loadPbrTexture(m, OF_MATERIAL_TEXTURE_DISPLACEMENT, folder + "/disp.png");
				m.setDisplacementStrength(displacementStrength);
				m.setNormalGeomToNormalMapMix(normalMapMix);
			}
		}
		return *cache[i];
	}
}
