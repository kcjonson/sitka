// The controls through the dispatcher, where they hold logic: what a press, a key or a drag does to
// each, and TextEditor's editing on its own; then a theme's text transform reaching the labels the
// controls build from their styles, measured on the null backend. Headless; nothing draws.

#include "sitka/Context.h"
#include "sitka/Drag.h"
#include "sitka/components/Button.h"
#include "sitka/components/Checkbox.h"
#include "sitka/components/RadioGroup.h"
#include "sitka/components/SegmentedControl.h"
#include "sitka/components/Select.h"
#include "sitka/components/Slider.h"
#include "sitka/components/TabBar.h"
#include "sitka/components/TextEditor.h"
#include "sitka/components/TextInput.h"
#include "sitka/components/Toggle.h"
#include "sitka/components/TreeView.h"
#include "sitka/debug/TreeSnapshot.h"
#include "sitka/theme/Tokens.h"

#include "BaseShader.h"
#include "TestFont.h"
#include "cedar/backend/NullBackend.h"
#include "cedar/primitives/Primitives.h"

#include <theme_test/Tokens.h>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sitka {

	namespace {

		using sitka::InputEvent;
		using sitka::Key;

		constexpr sitka::DeviceId kKeyboard{.kind = sitka::DeviceKind::Keyboard};

		class UiControlsTest : public ::testing::Test {
		  protected:
			// A press and a release at a point in the viewport.
			void click(cedar::Vec2 at) {
				context.layout();
				context.dispatch({.type = InputEvent::Type::PointerDown, .mouseButton = sitka::MouseButton::Left, .position = at});
				context.dispatch({.type = InputEvent::Type::PointerUp, .mouseButton = sitka::MouseButton::Left, .position = at});
				context.layout();
			}

			void key(Key pressed, std::uint8_t mods = 0) {
				context.dispatch({.type = InputEvent::Type::KeyDown, .device = kKeyboard, .mods = mods, .key = pressed});
				context.dispatch({.type = InputEvent::Type::KeyUp, .device = kKeyboard, .mods = mods, .key = pressed});
				context.layout();
			}

			void type(std::string_view text) {
				for (const char c : text) {
					context.dispatch({.type = InputEvent::Type::Char, .device = kKeyboard, .codepoint = static_cast<char32_t>(c)});
				}
				context.layout();
			}

			// The middle of a component's box on screen.
			cedar::Vec2 middleOf(const Component& component) {
				context.layout();
				const cedar::Rect box = component.screenBounds();
				return {box.x + box.width * 0.5F, box.y + box.height * 0.5F};
			}

			// The root's children as the tree snapshot reports them.
			nlohmann::json snapshot() {
				context.layout();
				return nlohmann::json::parse(treeJson(&context, "", {800.0F, 600.0F}))["roots"][0]["children"];
			}

			Context		   context{{800.0F, 600.0F}};
			Ref<Component> root = context.root();
		};

	} // namespace

	TEST_F(UiControlsTest, AButtonPressesByPointerAndByKeyButNotDisabled) {
		int			presses = 0;
		Ref<Button> button = root.addChild<Button>({.label = "Go", .onPress = [&] { ++presses; }});
		click(middleOf(*button.get()));
		EXPECT_EQ(presses, 1);
		ASSERT_TRUE(button.get()->isFocused()); // the press took focus
		key(Key::Enter);
		key(Key::Space);
		EXPECT_EQ(presses, 3);
		button.get()->setEnabled(false);
		click(middleOf(*button.get()));
		EXPECT_EQ(presses, 3);
	}

	// A subclass hears each change of hover, press and focus, as a button that lifts on hover would, and
	// a key's activation shows a press for state.pressed.hold, which the snapshot reports.
	TEST_F(UiControlsTest, AControlHearsItsInteractionChangeAndAKeyPressShowsForAMoment) {
		class Watched : public Button {
		  public:
			using Button::Button;
			std::vector<InteractionState> seen;

		  protected:
			void onInteractionChanged(const InteractionState& previous) override {
				EXPECT_NE(previous, interaction());
				seen.push_back(interaction());
			}
		};
		Ref<Watched>	  button = root.addChild<Watched>({.label = "Go"});
		const cedar::Vec2 middle = middleOf(*button.get());
		const auto		  last = [&] {
			   return button.get()->seen.back();
		};
		context.dispatch({.type = InputEvent::Type::PointerMove, .position = middle});
		EXPECT_TRUE(last().hovered);
		context.dispatch({.type = InputEvent::Type::PointerDown, .mouseButton = sitka::MouseButton::Left, .position = middle});
		EXPECT_TRUE(last().pressed);
		EXPECT_TRUE(last().focused); // the press gave it focus
		EXPECT_FALSE(last().focusVisible);
		context.dispatch({.type = InputEvent::Type::PointerUp, .mouseButton = sitka::MouseButton::Left, .position = middle});
		EXPECT_FALSE(last().pressed);
		context.dispatch({.type = InputEvent::Type::PointerMove, .position = {700.0F, 500.0F}});
		EXPECT_FALSE(last().hovered);

		const auto	 changes = button.get()->seen.size();
		const double hold = context.getTheme().get(tokens::state::pressed::hold) / 1000.0;
		key(Key::Enter);
		ASSERT_GT(button.get()->seen.size(), changes);
		EXPECT_TRUE(last().pressed);
		EXPECT_TRUE(snapshot()[0]["state"]["pressed"].get<bool>());
		context.update(hold * 0.5);
		EXPECT_TRUE(last().pressed);
		context.update(hold);
		EXPECT_FALSE(last().pressed);
		EXPECT_FALSE(snapshot()[0]["state"]["pressed"].get<bool>());
	}

	// Fill, border, label and icon together, so a clear-fill button still reads as disabled; once, not
	// again in its fill.
	TEST_F(UiControlsTest, ADisabledControlFadesWholeAtTheDisabledOpacity) {
		Ref<Button> on = root.addChild<Button>({.label = "On"});
		Ref<Button> off = root.addChild<Button>({.enabled = false, .position = {0.0F, 40.0F}, .label = "Off"});
		const float disabled = context.getTheme().get(tokens::state::disabled::opacity);
		const auto	labelOpacity = [](const nlohmann::json& button) {
			 for (const nlohmann::json& child : button["children"]) {
				 if (child["type"] == "Text") {
					 return child["opacity"].get<float>();
				 }
			 }
			 return -1.0F;
		};
		const nlohmann::json nodes = snapshot();
		EXPECT_FLOAT_EQ(nodes[0]["opacity"].get<float>(), 1.0F);
		EXPECT_FLOAT_EQ(labelOpacity(nodes[0]), 1.0F);
		EXPECT_FLOAT_EQ(nodes[1]["opacity"].get<float>(), disabled);
		EXPECT_FLOAT_EQ(labelOpacity(nodes[1]), disabled);
		on.get()->setEnabled(false);
		off.get()->setEnabled(true);
		const nlohmann::json flipped = snapshot();
		EXPECT_FLOAT_EQ(labelOpacity(flipped[0]), disabled);
		EXPECT_FLOAT_EQ(labelOpacity(flipped[1]), 1.0F);
	}

	TEST_F(UiControlsTest, ACheckboxAndAToggleFlipOnAPress) {
		std::vector<bool> changes;
		Ref<Checkbox>	  box = root.addChild<Checkbox>({.label = "Sound", .onChange = [&](bool on) { changes.push_back(on); }});
		Ref<Toggle> toggle = root.addChild<Toggle>({.position = {0.0F, 40.0F}, .label = "Music", .on = true, .onChange = [&](bool on) {
														changes.push_back(on);
													}});
		click(middleOf(*box.get()));
		click(middleOf(*toggle.get()));
		EXPECT_TRUE(box.get()->isChecked());
		EXPECT_FALSE(toggle.get()->isOn());
		EXPECT_EQ(changes, (std::vector<bool>{true, false}));
		const nlohmann::json nodes = snapshot();
		EXPECT_EQ(nodes[0]["value"], true);
		EXPECT_EQ(nodes[0]["state"]["selected"], true);
		EXPECT_EQ(nodes[1]["value"], false);
		EXPECT_EQ(nodes[1]["state"]["selected"], false);
	}

	// The box draws a dash, the tick, or neither, and a press takes an indeterminate one to a tick.
	TEST_F(UiControlsTest, AnIndeterminateCheckboxDrawsADashUntilAPress) {
		std::vector<bool> changes;
		Ref<Checkbox>	  box =
			root.addChild<Checkbox>({.label = "Coats", .indeterminate = true, .onChange = [&](bool on) { changes.push_back(on); }});
		const auto marks = [&] {
			const Component&  square = *context.find(box.get()->getChildren().front());
			std::vector<bool> shown;
			for (const ComponentId mark : square.getChildren()) {
				shown.push_back(context.find(mark)->isVisible());
			}
			return shown;
		};
		context.layout();
		EXPECT_EQ(marks(), (std::vector<bool>{false, false, true}));
		EXPECT_FALSE(box.get()->isChecked());
		EXPECT_EQ(snapshot()[0]["state"]["indeterminate"], true);

		click(middleOf(*box.get()));
		EXPECT_EQ(marks(), (std::vector<bool>{true, true, false}));
		EXPECT_FALSE(box.get()->isIndeterminate());
		EXPECT_EQ(changes, std::vector<bool>{true});

		box.get()->setIndeterminate(true);
		EXPECT_EQ(marks(), (std::vector<bool>{false, false, true})) << "whether it is checked or not";
		EXPECT_TRUE(box.get()->isChecked());
		EXPECT_EQ(changes, std::vector<bool>{true}) << "setting it calls nothing";
	}

	// The knob eases over motion.duration.fast, 100 ms in ui's tokens, and snaps under reduced motion.
	TEST_F(UiControlsTest, AToggleKnobSlidesThroughTheAnimator) {
		Ref<Toggle> toggle = root.addChild<Toggle>({.label = "Music"});
		context.layout();
		const Component& track = *context.find(toggle.get()->getChildren().front());
		const Component& knob = *context.find(track.getChildren().front());
		click(middleOf(*toggle.get()));
		EXPECT_FLOAT_EQ(knob.getPosition().x, 2.0F); // no time has passed
		context.update(0.05);
		EXPECT_GT(knob.getPosition().x, 2.0F);
		EXPECT_LT(knob.getPosition().x, 16.0F);
		context.update(1.0);
		EXPECT_FLOAT_EQ(knob.getPosition().x, 16.0F);

		context.setReducedMotion(true);
		click(middleOf(*toggle.get()));
		context.update(0.016);
		EXPECT_FLOAT_EQ(knob.getPosition().x, 2.0F);
	}

	TEST_F(UiControlsTest, ExclusiveChoicesSelectOneAndReportOnlyAChange) {
		std::vector<int>		 radios;
		std::vector<int>		 segments;
		std::vector<std::string> tabs;
		Ref<RadioGroup>			 group =
			root.addChild<RadioGroup>({.options = {"Easy", "Hard"}, .onChange = [&](int index) { radios.push_back(index); }});
		Ref<SegmentedControl> segmented = root.addChild<SegmentedControl>(
			{.position = {0.0F, 100.0F}, .size = {200.0F, kAuto}, .options = {"A", "B"}, .onChange = [&](int index) {
				 segments.push_back(index);
			 }}
		);
		Ref<TabBar> bar = root.addChild<TabBar>({
			.position = {0.0F, 200.0F},
			.tabs = {{.id = "crew", .label = "Crew"}, {.id = "cargo", .label = "Cargo"}},
			.onSelect = [&](const std::string& id) { tabs.push_back(id); },
		});
		context.layout();
		const auto childOf = [&](const Component& parent, std::size_t index) -> const Component& {
			return *context.find(parent.getChildren().at(index));
		};
		click(middleOf(childOf(*group.get(), 1)));
		click(middleOf(childOf(*group.get(), 1))); // already selected: no change
		click(middleOf(childOf(*segmented.get(), 1)));
		click(middleOf(childOf(*bar.get(), 2))); // after the bar's hairline
		EXPECT_EQ(group.get()->getSelected(), 1);
		EXPECT_EQ(radios, (std::vector<int>{1}));
		EXPECT_EQ(segments, (std::vector<int>{1}));
		EXPECT_EQ(tabs, (std::vector<std::string>{"cargo"}));
		EXPECT_EQ(bar.get()->getSelectedId(), "cargo");
		const nlohmann::json nodes = snapshot();
		EXPECT_EQ(nodes[0]["value"], 1);
		EXPECT_EQ(nodes[1]["value"], 1);
		EXPECT_EQ(nodes[1]["children"][1]["state"]["active"], true);
		EXPECT_EQ(nodes[2]["value"], "cargo");
	}

	TEST_F(UiControlsTest, ASliderFollowsADragSnapsAndStepsByKey) {
		std::vector<float> values;
		Ref<Slider>		   slider = root.addChild<Slider>(
			   {.size = {200.0F, 20.0F}, .min = 0.0F, .max = 10.0F, .step = 1.0F, .value = 2.0F, .onChange = [&](float v) {
					values.push_back(v);
				}}
		   );
		context.layout();
		const cedar::Rect box = slider.get()->screenBounds();
		context.dispatch(
			{.type = InputEvent::Type::PointerDown, .mouseButton = sitka::MouseButton::Left, .position = {box.x + 150.0F, 10.0F}}
		);
		context.dispatch({.type = InputEvent::Type::PointerMove, .position = {box.x + 400.0F, 10.0F}}); // captured, past the end
		context.dispatch(
			{.type = InputEvent::Type::PointerUp, .mouseButton = sitka::MouseButton::Left, .position = {box.x + 400.0F, 10.0F}}
		);
		EXPECT_FLOAT_EQ(slider.get()->getValue(), 10.0F);
		key(Key::Left);
		EXPECT_FLOAT_EQ(slider.get()->getValue(), 9.0F);
		EXPECT_EQ(values, (std::vector<float>{8.0F, 10.0F, 9.0F})); // 150 of 200 px is 7.5, snapped to 8
		slider.get()->setValue(4.4F);
		EXPECT_FLOAT_EQ(slider.get()->getValue(), 4.0F);
	}

	TEST_F(UiControlsTest, ATextInputTypesEditsCopiesPastesAndSubmits) {
		std::string	   clipboard = "pasted";
		std::string	   submitted;
		int			   changes = 0;
		Ref<TextInput> input = root.addChild<TextInput>({
			.placeholder = "Name",
			.onChange = [&](const std::string&) { ++changes; },
			.onSubmit = [&](const std::string& text) { submitted = text; },
		});
		context.setClipboard({.read = [&] { return clipboard; }, .write = [&](const std::string& text) { clipboard = text; }});
		click(middleOf(*input.get()));
		type("hello");
		key(Key::Backspace);
		EXPECT_EQ(input.get()->getText(), "hell");
		key(Key::A, sitka::ModControl);
		key(Key::C, sitka::ModControl);
		EXPECT_EQ(clipboard, "hell");
		key(Key::End);
		key(Key::V, sitka::ModControl);
		key(Key::V, sitka::ModControl);
		EXPECT_EQ(input.get()->getText(), "hellhellhell");
		type(" x"); // Space types a space rather than activating
		key(Key::Enter);
		EXPECT_EQ(submitted, "hellhellhell x");
		EXPECT_EQ(changes, 5 + 1 + 2 + 2);
	}

	TEST_F(UiControlsTest, ATreeOpensByPressAndByKeyAndKeepsItsRows) {
		std::vector<std::string> selected;
		Ref<TreeView>			 tree = root.addChild<TreeView>({
					   .size = {200.0F, kAuto},
					   .nodes =
				   {{.id = "food", .label = "Food", .children = {{.id = "bread", .label = "Bread"}, {.id = "fish", .label = "Fish"}}},
							{.id = "tools", .label = "Tools"}},
					   .onSelect = [&](const std::string& id) { selected.push_back(id); },
		   });
		context.layout();
		EXPECT_EQ(tree.get()->getChildren().size(), 2U);
		const ComponentId toolsRow = tree.get()->getChildren().back();
		click(middleOf(*context.find(tree.get()->getChildren().front())));
		ASSERT_EQ(tree.get()->getChildren().size(), 4U);
		EXPECT_EQ(tree.get()->getChildren().back(), toolsRow); // kept across the rebuild
		key(Key::Left);										   // the focused branch closes
		EXPECT_EQ(tree.get()->getChildren().size(), 2U);
		key(Key::Right);
		EXPECT_EQ(tree.get()->getChildren().size(), 4U);
		EXPECT_EQ(selected, (std::vector<std::string>{"food"}));
	}

	TEST(UiTextEditor, EditsByCharacterWordAndSelection) {
		TextEditor editor("caf\xC3\xA9 bar"); // café bar
		editor.left(false, true);			  // before "bar"
		editor.left(false, false);
		EXPECT_TRUE(editor.backspace()); // the é, both its bytes
		EXPECT_EQ(editor.text(), "caf bar");
		editor.home(false);
		editor.right(true, true); // selects "caf"
		EXPECT_EQ(editor.selectedText(), "caf");
		EXPECT_TRUE(editor.insert("dog"));
		EXPECT_EQ(editor.text(), "dog bar");
		std::string removed;
		editor.selectAll();
		EXPECT_TRUE(editor.cut(removed));
		EXPECT_EQ(removed, "dog bar");
		EXPECT_FALSE(editor.backspace());

		TextEditor limited("", 3);
		limited.insert("abcdef");
		EXPECT_EQ(limited.text(), "abc");
		limited.moveTo(1, false);
		limited.moveTo(3, true);
		EXPECT_TRUE(limited.insert("Z"));
		EXPECT_EQ(limited.text(), "aZ");
	}

	TEST(UiTextEditor, ACaretNeverSitsInsideACharacter) {
		// a, é, € and 😀, one to four bytes. A pointer landing on any byte puts the caret at the start
		// of the character holding it, and the arrows, backspace and delete take a character at a time.
		TextEditor					   editor("a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80");
		const std::vector<std::size_t> boundaries{0, 1, 3, 6, 10};
		for (std::size_t offset = 0; offset <= editor.text().size(); ++offset) {
			editor.moveTo(offset, false);
			EXPECT_EQ(editor.caret(), *(std::ranges::upper_bound(boundaries, offset) - 1)) << "offset " << offset;
		}
		editor.home(false);
		for (std::size_t i = 1; i < boundaries.size(); ++i) {
			editor.right(false, false);
			EXPECT_EQ(editor.caret(), boundaries[i]);
		}
		editor.moveTo(4, true); // a drag into the € selects from its start
		EXPECT_EQ(editor.selectedText(), "\xE2\x82\xAC\xF0\x9F\x98\x80");
		editor.end(false);
		EXPECT_TRUE(editor.backspace());
		EXPECT_EQ(editor.text(), "a\xC3\xA9\xE2\x82\xAC");
		editor.home(false);
		editor.right(false, false);
		EXPECT_TRUE(editor.deleteForward());
		EXPECT_EQ(editor.text(), "a\xE2\x82\xAC");

		// Ill-formed bytes, set or pasted, are kept as U+FFFD, so no edit joins them into a character
		// around the caret: deleting the A from E2 82 A AC would otherwise leave it inside a €.
		const std::string replacement = "\xEF\xBF\xBD";
		TextEditor		  joined(
			   "\xE2\x82"
				   "A\xAC"
		   );
		EXPECT_EQ(joined.text(), replacement + "A" + replacement);
		joined.moveTo(4, false);
		EXPECT_TRUE(joined.backspace());
		EXPECT_EQ(joined.text(), replacement + replacement);
		EXPECT_EQ(joined.caret(), 3U);
		EXPECT_TRUE(joined.insert("\xF0\x9F")); // a paste of four bytes cut short, between the two
		EXPECT_EQ(joined.text(), replacement + replacement + replacement);
		EXPECT_EQ(joined.caret(), 6U);
	}

	namespace {

		// Over a font on the null backend, so text measures.
		class UiMeasuredTextTest : public UiControlsTest {
		  protected:
			void SetUp() override {
				cedar::Primitives::init(std::make_unique<cedar::backend::NullBackend>(), base_shader::source());
				font.emplace();
				ASSERT_TRUE(font->loaded);
			}

			void TearDown() override {
				font.reset(); // its atlas goes while the backend is there
				cedar::Primitives::shutdown();
			}

			std::optional<test::TestFont> font;
		};

	} // namespace

	// --- Selecting all on focus ---

	namespace {

		class UiSelectAllOnFocusTest : public UiMeasuredTextTest {
		  protected:
			Ref<TextInput> add(std::string text, bool selectAllOnFocus = true) {
				Ref<TextInput> input = root.addChild<TextInput>({.text = std::move(text), .selectAllOnFocus = selectAllOnFocus});
				context.layout();
				return input;
			}

			void pointer(InputEvent::Type type, cedar::Vec2 at) {
				context.dispatch({.type = type, .mouseButton = sitka::MouseButton::Left, .position = at});
				context.layout();
			}

			// Just inside the text's left edge, so a press there is at offset 0.
			cedar::Vec2 textStart(const TextInput& input) {
				const cedar::Rect box = shownText(input).screenBounds();
				return {box.x + 1.0F, box.y + box.height * 0.5F};
			}

			const Text& shownText(const TextInput& input) const {
				const Component* field = context.find(input.getChildren().front());
				for (const ComponentId id : field->getChildren()) {
					if (const auto* text = dynamic_cast<const Text*>(context.find(id))) {
						return *text;
					}
				}
				throw std::logic_error("a TextInput without its text");
			}
		};

	} // namespace

	TEST_F(UiSelectAllOnFocusTest, FocusByKeyOrCodeSelectsAllAndBlurDropsIt) {
		Ref<TextInput> first = add("200");
		Ref<TextInput> second = add("300");
		Ref<TextInput> empty = add("");
		context.focusNext();
		EXPECT_EQ(first.get()->getEditor().selectedText(), "200");
		key(Key::Tab);
		EXPECT_FALSE(first.get()->getEditor().hasSelection());
		EXPECT_EQ(second.get()->getEditor().selectedText(), "300");
		context.focus(empty);
		EXPECT_FALSE(empty.get()->getEditor().hasSelection());
		type("7");
		EXPECT_EQ(empty.get()->getText(), "7");
		context.focus(first);
		type("50");
		EXPECT_EQ(first.get()->getText(), "50");
	}

	TEST_F(UiSelectAllOnFocusTest, TheClickThatFocusesSelectsAllAndTheNextPlacesTheCaret) {
		Ref<TextInput>	  input = add("200");
		const cedar::Vec2 at = textStart(*input.get());
		click(at);
		EXPECT_EQ(input.get()->getEditor().selectedText(), "200");
		click(at);
		EXPECT_FALSE(input.get()->getEditor().hasSelection());
		EXPECT_EQ(input.get()->getEditor().caret(), 0U);
		context.clearFocus();
		click(at);
		type("50");
		EXPECT_EQ(input.get()->getText(), "50");
	}

	TEST_F(UiSelectAllOnFocusTest, TheFocusingPressSelectsByDraggingOnlyPastTheThreshold) {
		Ref<TextInput>	  input = add("a longer value, much wider than the field it is in");
		const cedar::Vec2 at = textStart(*input.get());
		const float		  startX = shownText(*input.get()).screenBounds().x;
		const auto&		  editor = input.get()->getEditor();
		pointer(InputEvent::Type::PointerDown, at);
		pointer(InputEvent::Type::PointerMove, at + cedar::Vec2{kDragThreshold, 0.0F});
		EXPECT_EQ(editor.selectedText(), editor.text());
		EXPECT_FLOAT_EQ(shownText(*input.get()).screenBounds().x, startX); // held still under the press
		pointer(InputEvent::Type::PointerMove, at + cedar::Vec2{60.0F, 0.0F});
		EXPECT_EQ(editor.selection().first, 0U);
		EXPECT_GT(editor.caret(), 0U);
		EXPECT_LT(editor.caret(), editor.text().size());
		pointer(InputEvent::Type::PointerMove, at + cedar::Vec2{1.0F, 0.0F}); // back inside it, still a drag
		EXPECT_FALSE(editor.hasSelection());
		pointer(InputEvent::Type::PointerUp, at);

		context.clearFocus();
		pointer(InputEvent::Type::PointerDown, at);
		pointer(InputEvent::Type::PointerMove, at + cedar::Vec2{2.0F, 1.0F});
		pointer(InputEvent::Type::PointerUp, at + cedar::Vec2{2.0F, 1.0F});
		EXPECT_EQ(editor.selectedText(), editor.text());
		// Released, it scrolls to the caret, which leaves the text's end at the field's.
		const cedar::Rect field = context.find(input.get()->getChildren().front())->screenBounds();
		const cedar::Rect text = shownText(*input.get()).screenBounds();
		EXPECT_LT(text.x, startX);
		EXPECT_NEAR(text.x + text.width, field.x + field.width, 2.0F);
	}

	TEST_F(UiSelectAllOnFocusTest, SetTextKeepsAllSelectedButNotAnEditsCaret) {
		Ref<TextInput> input = add("200");
		context.focus(input);
		input.get()->setText("1250");
		EXPECT_EQ(input.get()->getEditor().selectedText(), "1250");
		type("5");
		input.get()->setText("5");
		EXPECT_FALSE(input.get()->getEditor().hasSelection());
		type("0");
		EXPECT_EQ(input.get()->getText(), "50");
		input.get()->selectAll();
		type("7");
		EXPECT_EQ(input.get()->getText(), "7");
	}

	TEST_F(UiSelectAllOnFocusTest, SetTextSelectsAllInAnEmptyFieldUntilTheUserEmptiesIt) {
		Ref<TextInput> input = add("");
		context.focus(input);
		input.get()->setText("200");
		type("5");
		EXPECT_EQ(input.get()->getText(), "5");
		key(Key::Backspace);
		input.get()->setText("0");
		EXPECT_FALSE(input.get()->getEditor().hasSelection());
	}

	TEST_F(UiSelectAllOnFocusTest, SetTextUnderTheFocusingPressHoldsStillAndACancelEndsThePress) {
		Ref<TextInput> input = add("a longer value, much wider than the field it is in");
		context.focus(input); // scrolled to its end
		context.clearFocus();
		context.layout();
		const float		  heldX = shownText(*input.get()).screenBounds().x;
		const cedar::Vec2 middle = middleOf(*input.get());
		pointer(InputEvent::Type::PointerDown, middle);
		input.get()->setText("another longer value, wider still than the field that it is in");
		context.layout();
		EXPECT_FLOAT_EQ(shownText(*input.get()).screenBounds().x, heldX);
		context.dispatch({.type = InputEvent::Type::FocusLost});
		context.layout();
		EXPECT_EQ(input.get()->getEditor().selectedText(), input.get()->getText());
		const cedar::Rect field = context.find(input.get()->getChildren().front())->screenBounds();
		const cedar::Rect text = shownText(*input.get()).screenBounds();
		EXPECT_NEAR(text.x + text.width, field.x + field.width, 2.0F);
	}

	TEST_F(UiSelectAllOnFocusTest, OffAPressPlacesTheCaretAndSelectsFromItsFirstMove) {
		Ref<TextInput>	  input = add("iiiiii", false);
		const cedar::Vec2 at = textStart(*input.get());
		const auto&		  editor = input.get()->getEditor();
		context.focus(input);
		EXPECT_FALSE(editor.hasSelection());
		context.clearFocus();
		pointer(InputEvent::Type::PointerDown, at);
		EXPECT_EQ(editor.caret(), 0U);
		EXPECT_FALSE(editor.hasSelection());
		pointer(InputEvent::Type::PointerMove, at + cedar::Vec2{kDragThreshold - 1.0F, 0.0F});
		EXPECT_TRUE(editor.hasSelection());
		pointer(InputEvent::Type::PointerUp, at + cedar::Vec2{kDragThreshold - 1.0F, 0.0F});
		key(Key::A, sitka::ModControl);
		input.get()->setText("200");
		EXPECT_FALSE(editor.hasSelection());
		key(Key::A, sitka::ModControl);
		context.clearFocus();
		EXPECT_TRUE(editor.hasSelection());
	}

	// --- Themed labels ---

	namespace {

		// The test theme, which puts capitals on ui's button, tab, segment and select.
		class UiThemedLabelsTest : public UiMeasuredTextTest {
		  protected:
			void SetUp() override {
				ASSERT_NO_FATAL_FAILURE(UiMeasuredTextTest::SetUp());
				ThemeLoad load = Theme::load({.tokens = &theme_test::tokenTable()});
				ASSERT_TRUE(load.ok());
				context.setTheme(std::move(load.theme));
			}

			// The first Text under a control, depth first.
			const Text* labelOf(const Component& control) const {
				for (const ComponentId id : control.getChildren()) {
					const Component* child = context.find(id);
					if (const auto* text = dynamic_cast<const Text*>(child)) {
						return text;
					}
					if (const Text* inner = child != nullptr ? labelOf(*child) : nullptr) {
						return inner;
					}
				}
				return nullptr;
			}
		};

	} // namespace

	TEST_F(UiThemedLabelsTest, AThemesTextTransformReachesEachControlsLabelUnlessCodeSetsOne) {
		const Ref<Button> themed = root.addChild<Button>({.label = "go"});
		const Ref<Button> plain =
			root.addChild<Button>({.position = {0.0F, 40.0F}, .style = {.textTransform = cedar::TextTransform::None}, .label = "go"});
		const Ref<TabBar>			bar = root.addChild<TabBar>({.position = {0.0F, 80.0F}, .tabs = {{.id = "crew", .label = "Crew"}}});
		const Ref<SegmentedControl> segmented = root.addChild<SegmentedControl>({.position = {0.0F, 120.0F}, .options = {"A", "B"}});
		const Ref<Select>			select =
			root.addChild<Select>({.position = {0.0F, 160.0F}, .options = {{.label = "go", .value = "go"}}, .value = "go"});
		const std::array<const Component*, 4> themedControls{themed.get(), bar.get(), segmented.get(), select.get()};
		for (const Component* control : themedControls) {
			const Text* label = labelOf(*control);
			ASSERT_NE(label, nullptr) << control->typeName();
			EXPECT_EQ(label->getStyle().textTransform, cedar::TextTransform::Uppercase) << control->typeName();
		}
		EXPECT_EQ(labelOf(*plain.get())->getStyle().textTransform, cedar::TextTransform::None);

		// Each button's label measures what it draws, as the tree snapshot reports it.
		const Style&			labelStyle = labelOf(*themed.get())->getStyle();
		const float				scale = labelStyle.fontSize.value_or(16.0F) / 16.0F;
		const cedar::FontFamily family = labelStyle.fontFamily.value_or(cedar::FontFamily::Default);
		const float				capitals = font->renderer.MeasureText("GO", scale, family).x;
		const float				smalls = font->renderer.MeasureText("go", scale, family).x;
		ASSERT_GT(capitals, smalls);
		const nlohmann::json nodes = snapshot();
		const auto			 measuredLabel = [](const nlohmann::json& button) {
			  for (const nlohmann::json& child : button["children"]) {
				  if (child["type"] == "Text") {
					  return child["text"]["measured"]["w"].get<float>();
				  }
			  }
			  return -1.0F;
		};
		EXPECT_FLOAT_EQ(measuredLabel(nodes[0]), capitals);
		EXPECT_FLOAT_EQ(measuredLabel(nodes[1]), smalls);

		// A theme without it takes it off again.
		context.setTheme(Theme::load({}).theme);
		for (const Component* control : themedControls) {
			EXPECT_FALSE(labelOf(*control)->getStyle().textTransform.has_value()) << control->typeName();
		}
		EXPECT_EQ(labelOf(*plain.get())->getStyle().textTransform, cedar::TextTransform::None);
	}

} // namespace sitka
