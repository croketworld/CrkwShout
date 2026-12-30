include(${CMAKE_CURRENT_LIST_DIR}/CorrectVstgui.cmake)

# On Linux, VSTGUI has no clipboard: this gives it the one of the plug-in.
function(crkwshout_add_linux_clipboard)
  crkwshout_correct_vstgui(platform/linux/linuxfactory.cpp
    "#include \"linuxfactory.h\""
    "#include \"linuxfactory.h\"\n#include \"LinuxClipboard.h\"\n#include \"../../cdropsource.h\""
    "\t// TODO: Linux Clipboard Implementation\n\treturn false;"
    "\tconst void* text = nullptr;\n\tauto type = IDataPackage::kError;\n\tconst auto size = data && data->getCount () ? data->getData (0, text, type) : 0;\n\treturn type == IDataPackage::kText\n\t\t&& crkwshout::plugin::LinuxClipboard::shared ().write ({static_cast<const char*> (text), size}, impl->runLoop);"
    "\t// TODO: Linux Clipboard Implementation\n\treturn nullptr;"
    "\tconst auto text = crkwshout::plugin::LinuxClipboard::shared ().read ();\n\treturn text ? CDropSource::create (text->data (), static_cast<uint32_t> (text->size ()), IDataPackage::kText) : nullptr;")
  target_sources(vstgui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/LinuxClipboard.cpp)
  target_include_directories(vstgui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${vst3sdk_SOURCE_DIR}/vstgui4)
endfunction()
