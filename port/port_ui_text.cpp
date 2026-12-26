#include "port_ui_text.h"

#include <string_view>
#include <unordered_map>

#include "port_runtime_config.h"

extern "C" const char* Port_UiText(const char* english) {
    static const std::unordered_map<std::string_view, const char*> kSpanish = {
#include "port_ui_es.inc"
    };
    if (english == nullptr || *english == '\0' || !Port_Config_UiSpanish()) {
        return english;
    }
    const auto it = kSpanish.find(english);
    return it != kSpanish.end() ? it->second : english;
}
