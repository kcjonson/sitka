// The tree snapshot's schema: the same fields on every node, null for what is unknown or doesn't
// apply, local and screen bounds, and a bad id that doesn't throw. After worldsim's
// libs/ui/debug/UiTreeSerializer.test.cpp (a4226e17).

#include "sitka/debug/TreeSnapshot.h"

#include "sitka/Context.h"
#include "sitka/shapes/Rectangle.h"
#include "sitka/shapes/Text.h"

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace sitka {

	namespace {
		constexpr cedar::Vec2 kViewport{800.0F, 600.0F};
	} // namespace

	TEST(UiTreeSnapshotTest, ASceneWithoutUiHasNoRoots) {
		const nlohmann::json tree = nlohmann::json::parse(treeJson(nullptr, "menu", kViewport));
		EXPECT_EQ(tree["scene"], "menu");
		EXPECT_EQ(tree["viewport"]["width"], 800);
		EXPECT_EQ(tree["viewport"]["height"], 600);
		EXPECT_TRUE(tree["roots"].empty());
	}

	TEST(UiTreeSnapshotTest, EveryNodeHasTheSameFieldsWithNullForUnknowns) {
		Context		   context(kViewport);
		Ref<Component> panel = context.root().addChild<Component>({.id = "panel", .position = {100.0F, 50.0F}, .size = {200.0F, 100.0F}});
		panel.addChild<Rectangle>({
			.position = {10.0F, 10.0F},
			.size = {20.0F, 20.0F},
			.style = {.backgroundColor = cedar::Color::red(), .boxShadow = cedar::BoxShadow{.blur = 4.0F}, .opacity = 0.5F},
			.zIndex = 2,
		});
		panel.addChild<Text>({.size = {50.0F, 20.0F}, .text = "hello"});
		context.layout();

		const nlohmann::json tree = nlohmann::json::parse(treeJson(&context, "game", kViewport));
		ASSERT_EQ(tree["roots"].size(), 1U);
		const nlohmann::json& root = tree["roots"][0];
		EXPECT_EQ(root["id"], "root");
		EXPECT_EQ(root["isolation"], true);
		const nlohmann::json& panelNode = root["children"][0];
		const nlohmann::json& rect = panelNode["children"][0];
		const nlohmann::json& text = panelNode["children"][1];

		for (const nlohmann::json* node : {&root, &panelNode, &rect, &text}) {
			for (const char* field :
				 {"id",		   "type",			"bounds",		  "screenBounds", "margin", "zIndex",		 "isolation",
				  "key",	   "visible",		"enabled",		  "opacity",	  "clip",	"contentOffset", "transform",
				  "focusable", "pointerEvents", "handlesPointer", "state",		  "text",	"value",		 "style",
				  "inkBounds", "children"}) {
				EXPECT_TRUE(node->contains(field)) << field;
			}
		}
		EXPECT_TRUE(panelNode["zIndex"].is_null());
		EXPECT_TRUE(rect["id"].is_null());
		EXPECT_TRUE(rect["text"].is_null());
		EXPECT_TRUE(rect["clip"].is_null());
		EXPECT_EQ(rect["type"], "Rectangle");
		EXPECT_EQ(rect["zIndex"], 2);
		EXPECT_EQ(rect["bounds"]["x"], 10.0F);
		EXPECT_EQ(rect["screenBounds"]["x"], 110.0F);
		EXPECT_EQ(rect["screenBounds"]["y"], 60.0F);
		EXPECT_EQ(rect["inkBounds"]["x"], 106.0F);
		EXPECT_EQ(rect["opacity"], 0.5F);
		EXPECT_EQ(rect["style"]["fill"], nlohmann::json::array({1.0F, 0.0F, 0.0F, 1.0F}));
		EXPECT_TRUE(rect["style"]["border"].is_null());
		EXPECT_EQ(text["type"], "Text");
		EXPECT_EQ(text["text"]["content"], "hello");
		EXPECT_GT(rect["key"].get<int>(), text["key"].get<int>()); // the zIndex lifts it over the text after it
	}

	TEST(UiTreeSnapshotTest, NothingUnderAHiddenComponentIsVisible) {
		Context context(kViewport);
		for (const char* id : {"shown", "faded", "hidden", "undisplayed"}) {
			context.root().addChild<Component>({.id = id}).addChild<Component>({}).addChild<Component>({});
		}
		const std::vector<ComponentId> panels = context.root().get()->getChildren();
		context.find(panels[1])->setStyle({.opacity = 0.0F});
		context.find(panels[2])->setVisible(false);
		context.find(panels[3])->setLayout({.display = Display::None});
		context.layout();

		const nlohmann::json  tree = nlohmann::json::parse(treeJson(&context, "game", kViewport));
		const nlohmann::json& nodes = tree["roots"][0]["children"];
		ASSERT_EQ(nodes.size(), 4U);
		for (const nlohmann::json& panel : nodes) {
			const bool			  visible = panel["id"] == "shown" || panel["id"] == "faded";
			const nlohmann::json& child = panel["children"][0];
			EXPECT_EQ(panel["visible"], visible) << panel["id"];
			EXPECT_EQ(child["visible"], visible) << panel["id"];
			EXPECT_EQ(child["children"][0]["visible"], visible) << panel["id"];
			EXPECT_EQ(child["opacity"], panel["id"] == "shown" ? 1.0F : 0.0F) << panel["id"];
		}
	}

	TEST(UiTreeSnapshotTest, ABadIdIsReplacedNotThrown) {
		Context context(kViewport);
		context.root().addChild<Component>({.id = "bad\xff", .size = {1.0F, 1.0F}});
		context.layout();
		std::string json;
		EXPECT_NO_THROW(json = treeJson(&context, "game", kViewport));
		EXPECT_NO_THROW(static_cast<void>(nlohmann::json::parse(json)));
	}

} // namespace sitka
