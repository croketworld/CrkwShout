include(${CMAKE_CURRENT_LIST_DIR}/CorrectVstgui.cmake)

# Two faults of VSTGUI with the keyboard on Linux.
function(crkwshout_correct_linux_keyboard)
  # With Control held it gets a control code instead of the letter, so Ctrl+A, C, V, X and Z did nothing.
  crkwshout_correct_vstgui(platform/linux/x11platform.cpp
    "\t\t\tkeyEvent.character = xkb_state_key_get_utf32 (xkbState, event.detail);"
    "\t\t\tkeyEvent.character = keyEvent.modifiers.is (ModifierKey::Control)\n\t\t\t\t? xkb_keysym_to_utf32 (ksym)\n\t\t\t\t: xkb_state_key_get_utf32 (xkbState, event.detail);")

  # When a click also brings the window to the front, the audio program gets the keyboard after the
  # click, and some of the keys never reached the text field. It takes the keyboard back.
  crkwshout_correct_vstgui(platform/linux/x11frame.cpp
    "#include \"../../cframe.h\""
    "#include \"../../cframe.h\"\n#include \"../../controls/ctextedit.h\""
    "\t\t\t\t\tframe->platformOnWindowActivate (true);"
    "\t\t\t\t\tframe->platformOnWindowActivate (true);\n\t\t\t\t\tif (auto view = dynamic_cast<CFrame*> (frame); view && dynamic_cast<CTextEdit*> (view->getFocusView ()))\n\t\t\t\t\t\txcb_set_input_focus (RunLoop::instance ().getXcbConnection (), XCB_INPUT_FOCUS_PARENT,\n\t\t\t\t\t\t\t\t\t\t\t window.getID (), XCB_CURRENT_TIME);")
endfunction()
