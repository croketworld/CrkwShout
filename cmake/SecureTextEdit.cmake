include(${CMAKE_CURRENT_LIST_DIR}/CorrectVstgui.cmake)

# On Linux, VSTGUI shows a password while it is typed and lets it be copied.
# This hides it, as Windows and macOS do.
function(crkwshout_hide_typed_passwords)
  crkwshout_correct_vstgui(platform/common/generictextedit.cpp
    "\tdrawPlatformText (context, getText ());"
    "\tif (callback->platformIsSecureTextEdit ())\n\t\tdrawPlatformText (context, UTF8String (toUTF8 (std::u16string (uString.size (), u'\\u2022'))));\n\telse\n\t\tdrawPlatformText (context, getText ());"
    "\t\tcharWidthCache[i] = getCharWidth (uString[i], i == 0 ? 0 : uString[i - 1]);"
    "\t\tcharWidthCache[i] = callback->platformIsSecureTextEdit ()\n\t\t\t? getCharWidth (u'\\u2022', i == 0 ? 0 : u'\\u2022')\n\t\t\t: getCharWidth (uString[i], i == 0 ? 0 : uString[i - 1]);"
    "\tif (editState.select_start == editState.select_end)\n\t\treturn false;"
    "\tif (editState.select_start == editState.select_end || callback->platformIsSecureTextEdit ())\n\t\treturn false;")
endfunction()
