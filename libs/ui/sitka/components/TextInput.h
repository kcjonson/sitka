#pragma once

// A single-line text field, after worldsim's TextInput (libs/ui/components/TextInput, a4226e17):
// its text clipped to its box and scrolled to keep the caret in view, a placeholder while empty, a
// selection, and the caret while it has focus. It edits with the keyboard (characters, Backspace
// and Delete, the arrows, Home and End, Shift to select, Ctrl for a word, Ctrl+A, and Ctrl+C, X and
// V through the scene's clipboard) and with the pointer (press to place the caret, drag to select).
// Up and down are left to directional focus; Enter calls onSubmit. Each edit calls onChange. Its
// theme style is sitka::styles::textInput.
//
// With selectAllOnFocus, gaining focus by key, code or pointer selects all the text, so typing
// replaces it, and losing focus drops the selection. The press that gives focus keeps everything
// selected until it travels past kDragThreshold, when it selects from where it landed, as any drag
// does; a press while focused places the caret. Until an edit, a caret move or a drag, setText leaves
// the new text all selected, an empty field's too.

#include "sitka/components/Control.h"
#include "sitka/components/TextEditor.h"
#include "sitka/shapes/Text.h"

#include <functional>
#include <string>

namespace sitka {

	class TextInput : public Control {
	  public:
		struct Args {
			UI_COMMON_ARGS
			std::string								text;
			std::string								placeholder;
			std::size_t								maxLength = 0; // characters; 0: no limit
			bool									selectAllOnFocus = false;
			std::function<void(const std::string&)> onChange;
			std::function<void(const std::string&)> onSubmit;
		};

		explicit TextInput(const Args& args);

		[[nodiscard]] const std::string& getText() const { return editor.text(); }
		// Replaces the text without calling onChange, the caret at the end and nothing selected, but for
		// selectAllOnFocus.
		void setText(std::string value);
		// Selects all the text, as Ctrl+A does, whether or not it has focus.
		void							selectAll();
		[[nodiscard]] const TextEditor& getEditor() const { return editor; }
		void							setStyle(const Style& declared) override;

		[[nodiscard]] const char* typeName() const override { return "TextInput"; }
		[[nodiscard]] StyleId	  themeStyle() const override;
		void					  describe(nlohmann::json& node) const override;

	  protected:
		void onMount() override;
		void render() override;
		void handlePointer(PointerEvent& event) override;
		void handleKey(KeyEvent& event) override;
		void onInteractionChanged(const InteractionState& previous) override;

	  private:
		[[nodiscard]] float		  widthOf(std::size_t bytes) const;
		[[nodiscard]] std::size_t offsetAt(float x) const;
		// The press that gave focus is still held and hasn't become a drag.
		[[nodiscard]] bool inFocusingPress() const { return pressGaveFocus && hasPointerCapture(); }
		void			   endFocusingPress();
		void			   edited(bool changed);
		void			   caretMoved();
		void			   show();

		TextEditor								editor;
		std::string								placeholder;
		std::function<void(const std::string&)> onChange;
		std::function<void(const std::string&)> onSubmit;
		float									scroll = 0.0F; // px the text is moved left to keep the caret in view
		bool									caretShown = false;
		bool									selectAllOnFocus;
		bool									allSelected = false; // by selectAllOnFocus, and not edited or moved since
		bool									pressGaveFocus = false;
		cedar::Vec2								pressAt{0.0F, 0.0F}; // in the ui's px
		std::size_t								pressOffset = 0;
		Ref<Component>							field;
		Ref<Rectangle>							selectionBox;
		Ref<Text>								shownText;
		Ref<Text>								placeholderText;
		Ref<Rectangle>							caretBar;
	};

} // namespace sitka
