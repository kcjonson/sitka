// An Icon through the scene's icon service and Primitives on the null backend. Headless; no GL.

#include "sitka/shapes/Icon.h"
#include "sitka/Context.h"

#include "BaseShader.h"
#include "cedar/backend/NullBackend.h"
#include "cedar/primitives/Primitives.h"

#include <icon_test/Icons.h>

#include <gtest/gtest.h>

#include <memory>

namespace sitka {

	class IconDrawTest : public ::testing::Test {
	  protected:
		void SetUp() override {
			auto owned = std::make_unique<cedar::backend::NullBackend>();
			gpu = owned.get();
			cedar::Primitives::init(std::move(owned), base_shader::source());
			cedar::Primitives::setCoordinateSystem(nullptr);
			cedar::Primitives::setViewport(800, 600);
			gpu->clearRecord();
		}

		void TearDown() override { cedar::Primitives::shutdown(); }

		cedar::backend::NullBackend* gpu = nullptr;
	};

	// The atlas uploads on the first draw, as the service's texture; an unknown name draws nothing.
	TEST_F(IconDrawTest, AnIconDrawsOnItsAtlasAndAnUnknownOneDoesNot) {
		Context context({800.0F, 600.0F});
		ASSERT_TRUE(context.icons().add(icon_test::iconAtlas()));
		EXPECT_TRUE(context.icons().has("frame"));
		context.root().addChild<Icon>(
			{.position = {10.0F, 10.0F}, .size = {40.0F, 20.0F}, .style = {.color = cedar::Color(1.0F, 0.0F, 0.0F, 1.0F)}, .name = "frame"}
		);
		context.root().addChild<Icon>({.position = {60.0F, 10.0F}, .size = {20.0F, 20.0F}, .name = "nothing"});
		context.layout();

		cedar::Primitives::beginFrame();
		context.render();
		cedar::Primitives::endFrame();

		ASSERT_EQ(gpu->draws().size(), 1U);
		const cedar::TextureDesc* atlas = nullptr;
		for (const cedar::TextureHandle bound : gpu->draws()[0].call.textures) {
			if (const cedar::TextureDesc* desc = gpu->texture(bound); desc != nullptr) {
				ASSERT_EQ(atlas, nullptr) << "one atlas bound";
				atlas = desc;
			}
		}
		ASSERT_NE(atlas, nullptr);
		EXPECT_EQ(atlas->width, 96);
		EXPECT_EQ(atlas->format, cedar::TextureFormat::Rgb8);
	}

} // namespace sitka
