#include "sitka/icons/IconAtlas.h"

#include <icon_test/Icons.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

TEST(IconAtlasLoad, FindsIconsByNameAndBuildsTheirQuads) {
	std::string							  error;
	const std::optional<sitka::IconAtlas> atlas = sitka::IconAtlas::load(icon_test::iconAtlas(), error);
	ASSERT_TRUE(atlas.has_value()) << error;
	EXPECT_EQ(atlas->width(), 96);
	EXPECT_EQ(atlas->height(), 96);
	EXPECT_FLOAT_EQ(atlas->distanceRange(), 8.0F);
	EXPECT_EQ(atlas->pixels().size(), 96U * 96U * 3U);
	EXPECT_EQ(atlas->find("cornr"), nullptr);

	// frame is the fourth icon, the bottom-right cell; the rows upload bottom first, so its cell
	// is the bottom half of the texture, v from 0 to 0.5, sampled from half a texel in.
	const sitka::IconAtlas::Glyph* frame = atlas->find("frame");
	ASSERT_NE(frame, nullptr);
	EXPECT_NEAR(frame->uvMin.x, 48.5F / 96.0F, 1e-6F);
	EXPECT_NEAR(frame->uvMin.y, 0.5F / 96.0F, 1e-6F);
	EXPECT_NEAR(frame->uvMax.x, 95.5F / 96.0F, 1e-6F);
	EXPECT_NEAR(frame->uvMax.y, 47.5F / 96.0F, 1e-6F);

	// A 20 px icon: its quad reaches 3.5 of the em's 40 texels past each side.
	const auto quad = atlas->quad("frame", {100.0F, 50.0F}, 20.0F, {1.0F, 0.5F, 0.0F, 1.0F}, cedar::TextureHandle{});
	ASSERT_TRUE(quad.has_value());
	EXPECT_FLOAT_EQ(quad->position.x, 98.25F);
	EXPECT_FLOAT_EQ(quad->position.y, 48.25F);
	EXPECT_FLOAT_EQ(quad->size.x, 23.5F);
	EXPECT_FLOAT_EQ(quad->pixelRange, 8.0F);
	EXPECT_EQ(quad->color, glm::vec4(1.0F, 0.5F, 0.0F, 1.0F));
	EXPECT_FALSE(atlas->quad("nothing", {}, 20.0F, {}, cedar::TextureHandle{}).has_value());

	// The decoded pixels, bottom row first: corner's filled top-left quarter sits in the texture's
	// upper half (its cell is the bottom-left one in the PNG, rows 48 to 95 from the top).
	// Inside is where the median of the three channels is past the edge.
	const auto inside = [&](int x, int yFromBottom) {
		const unsigned char* texel = &atlas->pixels()[(static_cast<size_t>(yFromBottom) * 96 + static_cast<size_t>(x)) * 3];
		return std::max(std::min(texel[0], texel[1]), std::min(std::max(texel[0], texel[1]), texel[2])) > 127;
	};
	EXPECT_TRUE(inside(12, 95 - (48 + 12)));
	EXPECT_FALSE(inside(12, 95 - (48 + 36)));
}

// Linear filtering anywhere in an icon's quad, its edges included, reads the same whatever the
// cells around it hold.
TEST(IconAtlasLoad, SamplingAnIconTakesNothingFromItsNeighbours) {
	std::string							  error;
	const std::optional<sitka::IconAtlas> atlas = sitka::IconAtlas::load(icon_test::iconAtlas(), error);
	ASSERT_TRUE(atlas.has_value()) << error;
	constexpr int kCell = 48;
	constexpr int kSteps = 94; // half a texel each

	for (const char* name : {"arrow-up", "badge", "corner", "frame"}) {
		const sitka::IconAtlas::Glyph* glyph = atlas->find(name);
		ASSERT_NE(glyph, nullptr) << name;
		const glm::vec2 atlasSize(atlas->width(), atlas->height());
		const glm::vec2 middle = (glyph->uvMin + glyph->uvMax) * 0.5F * atlasSize;
		const int		cellX = static_cast<int>(middle.x) / kCell;
		const int		cellY = static_cast<int>(middle.y) / kCell;

		// The red channel at a uv, with every texel outside the icon's cell reading `outside`.
		const auto sample = [&](glm::vec2 uv, float outside) {
			const glm::vec2 at = uv * atlasSize - 0.5F;
			const glm::vec2 low = glm::floor(at);
			const glm::vec2 weight = at - low;
			const auto		texel = [&](int right, int up) {
				 const int x = std::clamp(static_cast<int>(low.x) + right, 0, atlas->width() - 1);
				 const int y = std::clamp(static_cast<int>(low.y) + up, 0, atlas->height() - 1);
				 if (x / kCell != cellX || y / kCell != cellY) {
					 return outside;
				 }
				 return static_cast<float>(atlas->pixels()[static_cast<size_t>(y * atlas->width() + x) * 3]);
			};
			return glm::mix(glm::mix(texel(0, 0), texel(1, 0), weight.x), glm::mix(texel(0, 1), texel(1, 1), weight.x), weight.y);
		};

		float mostTaken = 0.0F;
		for (int row = 0; row <= kSteps; ++row) {
			for (int column = 0; column <= kSteps; ++column) {
				const glm::vec2 uv = glm::mix(glyph->uvMin, glyph->uvMax, glm::vec2(column, row) / static_cast<float>(kSteps));
				mostTaken = std::max(mostTaken, std::abs(sample(uv, 255.0F) - sample(uv, 0.0F)));
			}
		}
		EXPECT_LT(mostTaken, 0.01F) << name; // of 255, float rounding
	}
}
