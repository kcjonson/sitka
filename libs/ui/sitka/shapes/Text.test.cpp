// overflow-wrap on a wrapping Text: where a word too long for its line breaks, how narrow a flex row
// takes the text, and that what is drawn is what was measured. On the null backend, in the test font at
// 10 px: a small letter is 5 px wide, a space 3, a line 12 high.

#include "sitka/shapes/Text.h"

#include "sitka/Context.h"
#include "sitka/debug/LayoutLint.h"

#include "BaseShader.h"
#include "TestFont.h"
#include "cedar/backend/NullBackend.h"
#include "cedar/primitives/BatchRenderer.h"
#include "cedar/primitives/Primitives.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace sitka {

	namespace {

		constexpr cedar::Vec2 kViewport{800.0F, 600.0F};

		class UiTextTest : public ::testing::Test {
		  protected:
			void SetUp() override {
				auto owned = std::make_unique<cedar::backend::NullBackend>();
				gpu = owned.get();
				cedar::Primitives::init(std::move(owned), base_shader::source());
				cedar::Primitives::setCoordinateSystem(nullptr);
				cedar::Primitives::setViewport(800, 600);
				font.emplace();
				ASSERT_TRUE(font->loaded);
			}

			void TearDown() override {
				font.reset(); // its atlas goes while the backend is there
				cedar::Primitives::shutdown();
			}

			// A wrapping text laid out in a box `width` wide, its height its own.
			Ref<Text> textIn(float width, const std::string& text, OverflowWrap overflowWrap) {
				Ref<Text> added = context.root().addChild<Text>(
					{.size = {width, kAuto}, .style = {.fontSize = 10.0F}, .text = text, .wrap = true, .overflowWrap = overflowWrap}
				);
				context.layout();
				return added;
			}

			cedar::backend::NullBackend*  gpu = nullptr;
			std::optional<test::TestFont> font;
			Context						  context{kViewport};
		};

	} // namespace

	TEST_F(UiTextTest, AWordTooLongForItsLineBreaksOnlyWhereOverflowWrapAllowsIt) {
		const std::string longWord(10, 'g');
		const Ref<Text>	  normal = textIn(22.0F, longWord, Text::Args{}.overflowWrap);
		EXPECT_EQ(normal.get()->measureExtent().size, cedar::Vec2(50.0F, 12.0F));
		EXPECT_EQ(lint(context, kViewport).violations.size(), 1U); // it runs past its box
		context.root().get()->removeChild(normal);

		for (const OverflowWrap breaks : {OverflowWrap::BreakWord, OverflowWrap::Anywhere}) {
			const Ref<Text> broken = textIn(22.0F, longWord, breaks);
			EXPECT_EQ(broken.get()->measureExtent().size, cedar::Vec2(20.0F, 36.0F)); // 4, 4 and 2 letters
			EXPECT_EQ(broken.get()->getSize().y, 36.0F);
			EXPECT_TRUE(lint(context, kViewport).clean());
			context.root().get()->removeChild(broken);

			const Ref<Text> narrow = textIn(3.0F, longWord, breaks); // narrower than a letter: one to a line
			EXPECT_EQ(narrow.get()->measureExtent().lines, 10);
			context.root().get()->removeChild(narrow);

			const Ref<Text> none = textIn(0.0F, longWord, breaks); // no width to break at
			EXPECT_EQ(none.get()->measureExtent().lines, 1);
			context.root().get()->removeChild(none);
		}
	}

	TEST_F(UiTextTest, ALongWordStartsItsOwnLineAndTheTextGoesOnAfterItsEnd) {
		const auto linesIn = [this](const std::string& text) {
			return textIn(25.0F, text, OverflowWrap::BreakWord).get()->measureExtent().lines;
		};
		EXPECT_EQ(linesIn("go gggggg"), 3); // go, ggggg, g: two letters would have fitted beside go
		EXPECT_EQ(linesIn("gggggg go"), 2); // ggggg, g go
		EXPECT_EQ(linesIn("  gggggg"), 2);	// no empty line for the spaces before it
		EXPECT_EQ(linesIn("go\ngggggg"), 3);
		EXPECT_EQ(linesIn("ggggg   gggggg"), 3); // nor for a run of them the line breaks in
		EXPECT_EQ(linesIn("go \n   gggggg"), 3);
		EXPECT_EQ(linesIn("go go go"), 2); // nothing too long, so as Normal wraps it
	}

	TEST_F(UiTextTest, AFlexRowTakesOnlyAnywhereTextNarrowerThanItsLongestWord) {
		const auto widthInRow = [this](OverflowWrap overflowWrap) {
			Ref<Component> row = context.root().addChild<Component>({.size = {40.0F, kAuto}, .layout = {.display = Display::Flex}});
			row.addChild<Component>({.size = {20.0F, 10.0F}, .layout = {.flexShrink = 0.0F}});
			const Ref<Text> text = row.addChild<Text>({
				.layout = {.flexShrink = 1.0F},
				.style = {.fontSize = 10.0F},
				.text = std::string(10, 'g'),
				.wrap = true,
				.overflowWrap = overflowWrap,
			});
			context.layout();
			return text.get()->getSize();
		};
		EXPECT_EQ(widthInRow(OverflowWrap::BreakWord), widthInRow(OverflowWrap::Normal));
		EXPECT_EQ(widthInRow(OverflowWrap::Anywhere), cedar::Vec2(20.0F, 36.0F));
	}

	// The row's padding, added to the text's width and taken off again, leaves it a rounding short.
	TEST_F(UiTextTest, AHuggingTextDrawsTheLinesItWasLaidOutOn) {
		const auto expectLines = [this](const std::string& text, float fontSize, OverflowWrap overflowWrap, int lines) {
			Ref<Component> column = context.root().addChild<Component>(
				{.size = {324.0F, kAuto},
				 .layout = {
					 .display = Display::Flex, .flexDirection = FlexDirection::Column, .padding = 11.0F, .alignItems = AlignItems::Start
				 }}
			);
			Ref<Component>	row = column.addChild<Component>({.layout = {.display = Display::Flex, .padding = 6.0F}});
			const Ref<Text> hugging =
				row.addChild<Text>({.style = {.fontSize = fontSize}, .text = text, .wrap = true, .overflowWrap = overflowWrap});
			context.layout();
			EXPECT_EQ(hugging.get()->measureExtent().lines, lines) << text << ", " << static_cast<int>(overflowWrap);
			EXPECT_FLOAT_EQ(hugging.get()->getSize().y, static_cast<float>(lines) * fontSize * 1.2F) << text;
			context.root().get()->removeChild(column);
		};
		for (const OverflowWrap overflowWrap : {OverflowWrap::Normal, OverflowWrap::BreakWord, OverflowWrap::Anywhere}) {
			expectLines("Ggo", 12.0F, overflowWrap, 1);
			expectLines("ggO Oggog O", 9.0F, overflowWrap, 1);
		}
	}

	TEST_F(UiTextTest, WhatIsDrawnIsWhatWasMeasuredAndNoCharacterIsCut) {
		// Ten characters, three of two bytes each, hugging in the 22 px its parent offers.
		Ref<Component> column = context.root().addChild<Component>(
			{.size = {22.0F, kAuto},
			 .layout = {.display = Display::Flex, .flexDirection = FlexDirection::Column, .alignItems = AlignItems::Start}}
		);
		const Ref<Text> text = column.addChild<Text>({
			.style = {.fontSize = 10.0F},
			.text = "ggg\xC3\xA9\xC3\xA9\xC3\xA9gggg",
			.wrap = true,
			.overflowWrap = OverflowWrap::Anywhere,
		});
		context.layout();
		EXPECT_EQ(text.get()->getSize(), cedar::Vec2(20.0F, 36.0F));

		gpu->clearRecord();
		cedar::Primitives::beginFrame();
		context.render();
		cedar::Primitives::endFrame();
		std::set<float> lineTops;
		float			right = 0.0F;
		std::size_t		drawn = 0;
		for (const cedar::backend::NullBackend::RecordedDraw& draw : gpu->draws()) {
			const std::span<const std::uint8_t> bytes = gpu->bufferContents(gpu->geometry(draw.call.geometry)->vertices);
			std::vector<cedar::BatchInstance>	quads(bytes.size() / sizeof(cedar::BatchInstance));
			std::memcpy(quads.data(), bytes.data(), quads.size() * sizeof(cedar::BatchInstance));
			for (std::uint32_t i = draw.call.firstInstance; i < draw.call.firstInstance + draw.call.instanceCount; ++i) {
				lineTops.insert(quads[i].corners[0].y);
				right = std::max(right, quads[i].corners[2].x);
				++drawn;
			}
		}
		EXPECT_EQ(drawn, 10U);
		EXPECT_EQ(lineTops.size(), 3U);
		EXPECT_FLOAT_EQ(right, 20.0F);
	}

} // namespace sitka
