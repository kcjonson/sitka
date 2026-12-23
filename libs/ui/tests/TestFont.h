#pragma once

// A font on the null backend, so text measures and lays out in a test: six glyphs whose advances are
// their widths, written as an atlas to a temporary folder. Primitives must be initialised first, and
// shut down after it goes. Any character it lacks measures as '?'.

#include <cedar/font/FontRenderer.h>
#include <cedar/primitives/Primitives.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace sitka::test {

	inline constexpr cedar::FontFamily kBody{0};

	// Capitals wider than small letters, so a measured width says which were measured. In ems: a space
	// is 0.3, a capital 0.8, a small letter and '?' 0.5, and a line 1.2.
	inline constexpr const char* kAtlasJson = R"({
		"atlas": { "type": "msdf", "distanceRange": 8, "size": 32, "width": 1, "height": 1, "yOrigin": "bottom" },
		"metrics": { "emSize": 1, "ascender": 0.9, "descender": -0.25, "lineHeight": 1.2 },
		"glyphs": [
			{ "unicode": 32, "advance": 0.3 },
			{ "unicode": 63, "advance": 0.5, "planeBounds": { "left": 0, "bottom": 0, "right": 0.5, "top": 0.5 }, "atlasBounds": { "left": 0, "bottom": 0, "right": 1, "top": 1 } },
			{ "unicode": 71, "advance": 0.8, "planeBounds": { "left": 0, "bottom": 0, "right": 0.8, "top": 0.5 }, "atlasBounds": { "left": 0, "bottom": 0, "right": 1, "top": 1 } },
			{ "unicode": 79, "advance": 0.8, "planeBounds": { "left": 0, "bottom": 0, "right": 0.8, "top": 0.5 }, "atlasBounds": { "left": 0, "bottom": 0, "right": 1, "top": 1 } },
			{ "unicode": 103, "advance": 0.5, "planeBounds": { "left": 0, "bottom": 0, "right": 0.5, "top": 0.5 }, "atlasBounds": { "left": 0, "bottom": 0, "right": 1, "top": 1 } },
			{ "unicode": 111, "advance": 0.5, "planeBounds": { "left": 0, "bottom": 0, "right": 0.5, "top": 0.5 }, "atlasBounds": { "left": 0, "bottom": 0, "right": 1, "top": 1 } }
		],
		"kerning": []
	})";

	// stbi_load needs a real image; the null backend keeps none of its pixels.
	inline constexpr unsigned char kOneTexelPng[] = {
		0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00,
		0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x90, 0x77, 0x53, 0xde, 0x00, 0x00, 0x00,
		0x0c, 0x49, 0x44, 0x41, 0x54, 0x78, 0xda, 0x63, 0x60, 0x60, 0x60, 0x00, 0x00, 0x00, 0x04, 0x00, 0x01, 0xc8,
		0xea, 0xeb, 0xf9, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
	};

	class TestFont {
	  public:
		TestFont() {
			std::filesystem::create_directories(folder);
			const cedar::FontAtlasSource body{
				.family = kBody, .pngPath = (folder / "body.png").string(), .jsonPath = (folder / "body.json").string()
			};
			std::ofstream(body.jsonPath, std::ios::binary) << kAtlasJson;
			std::ofstream(body.pngPath, std::ios::binary)
				.write(reinterpret_cast<const char*>(kOneTexelPng), static_cast<std::streamsize>(sizeof(kOneTexelPng)));
			loaded = renderer.Initialize(std::array{body}, kBody);
			cedar::Primitives::setFontRenderer(&renderer);
		}

		~TestFont() {
			cedar::Primitives::setFontRenderer(nullptr);
			std::error_code ignored;
			std::filesystem::remove_all(folder, ignored);
		}

		TestFont(const TestFont&) = delete;
		TestFont& operator=(const TestFont&) = delete;

		cedar::FontRenderer renderer;
		bool				loaded = false;

	  private:
		std::filesystem::path folder =
			std::filesystem::temp_directory_path() / ("sitka-test-font-" + std::to_string(std::random_device{}()));
	};

} // namespace sitka::test
