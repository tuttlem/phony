#include <phony/ui/ui.hpp>

#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
int failures{};
void expect(bool condition, const char* message) {
   if (!condition) {
      std::cerr << "FAIL: " << message << '\n';
      ++failures;
   }
}
} // namespace

int main() {
   using namespace phony::ui;
   input_adapter adapter;
   SDL_Event raw{};
   raw.type = SDL_KEYDOWN;
   raw.key.keysym.scancode = SDL_SCANCODE_RETURN;
   const auto activate = adapter.translate(raw);
   expect(activate.has_value() && activate->type == event::kind::key_down &&
              activate->pressed == key::accept,
          "adapter maps a physical activation key to a semantic UI action");
   raw.key.keysym.scancode = SDL_SCANCODE_F1;
   expect(!adapter.translate(raw).has_value(), "adapter ignores unbound physical keys");
   input_bindings custom;
   custom.up = SDL_SCANCODE_W;
   adapter.set_bindings(custom);
   raw.key.keysym.scancode = SDL_SCANCODE_W;
   const auto custom_up = adapter.translate(raw);
   expect(custom_up.has_value() && custom_up->pressed == key::up,
          "adapter accepts custom keyboard bindings");
   raw.type = SDL_CONTROLLERBUTTONDOWN;
   raw.cbutton.button = SDL_CONTROLLER_BUTTON_A;
   const auto gamepad_activate = adapter.translate(raw);
   expect(gamepad_activate.has_value() && gamepad_activate->pressed == key::accept,
          "adapter maps controller buttons to semantic UI actions");
   raw.type = SDL_TEXTINPUT;
   SDL_strlcpy(raw.text.text, "\xC3\xA9", sizeof(raw.text.text));
   const auto typed = adapter.translate(raw);
   expect(typed.has_value() && typed->type == event::kind::text && typed->text == "\xC3\xA9",
          "adapter preserves UTF-8 text input");
   raw.type = SDL_MOUSEBUTTONDOWN;
   raw.button.x = 42;
   raw.button.y = 99;
   raw.button.button = SDL_BUTTON_LEFT;
   const auto clicked = adapter.translate(raw);
   expect(clicked.has_value() && clicked->type == event::kind::pointer_press && clicked->x == 42 &&
              clicked->y == 99 && clicked->button == SDL_BUTTON_LEFT,
          "adapter preserves pointer position and button");
   raw.type = SDL_WINDOWEVENT;
   raw.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
   const auto lost_focus = adapter.translate(raw);
   expect(lost_focus.has_value() && lost_focus->type == event::kind::focus_lost,
          "adapter forwards focus loss");

   screen options{"options"};
   auto& disabled = options.add<button>("disabled", "Unavailable");
   disabled.set_enabled(false);
   auto& name = options.add<text_field>("name", "Ada", 12);
   auto& volume = options.add<slider>("volume", "Volume", 0, 3, 1);
   bool accepted{};
   options.add<button>("save", "Save", [&accepted] { accepted = true; });

   expect(options.focused() == &name, "first enabled focusable control receives focus");
   options.handle(event::text_input(" Lovelace"));
   expect(name.value() == "Ada Lovelace", "text input appends platform text");
   options.handle(event::key_down(key::backspace));
   expect(name.value() == "Ada Lovelac", "text field edits at cursor");
   name.set_value(std::string{"A\xC3\xA9"
                              "B"});
   name.handle(event::key_down(key::left));
   name.handle(event::key_down(key::backspace));
   expect(name.value() == "AB", "text field deletes an entire UTF-8 code point");
   options.handle(event::key_down(key::down));
   expect(options.focused() == &volume, "down skips disabled controls");
   options.handle(event::key_down(key::right));
   options.handle(event::key_down(key::right));
   options.handle(event::key_down(key::right));
   expect(volume.value() == 3, "slider clamps at maximum");
   options.handle(event::key_down(key::down));
   options.handle(event::key_down(key::accept));
   expect(accepted, "button invokes its callback");

   bool choice{};
   auto dialog = std::make_shared<confirm_dialog>("erase", "Delete save?", [&choice](bool value) {
      choice = value;
   });
   screen_stack stack;
   stack.push(std::make_shared<screen>("main"));
   stack.push(dialog);
   stack.handle(event::key_down(key::accept));
   expect(choice, "confirmation dialog accepts its first action");
   stack.handle(event::key_down(key::cancel));
   expect(stack.size() == 1U, "cancel pops an overlay screen");

   if (failures != 0)
      return EXIT_FAILURE;
   std::cout << "UI candidate tests passed\n";
}
