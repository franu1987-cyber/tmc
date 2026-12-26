#pragma once
/* What the port's menus see as "ImGui": the same functions, with labels run
 * through Port_UiText and, on an upright phone, rows that wrap instead of
 * running off the right edge. Include after every other header. */
#include <imgui.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>

#include "port_ui_text.h"

namespace PicoriUi {
using namespace ::ImGui;

inline bool sJoined = false; /* SameLine was called and nothing placed yet */
inline int sWrapDepth = 0;

inline bool Upright() {
    const ImVec2 d = ::ImGui::GetIO().DisplaySize;
    return d.y > d.x;
}

/* Translate the visible part of a label, keeping its ImGui identity. */
inline const char* L(const char* label) {
    static std::string ring[32];
    static unsigned next = 0;
    if (label == nullptr) {
        return label;
    }
    const std::string full(label);
    const size_t cut = full.find("##");
    const std::string shown = full.substr(0, cut);
    const char* text = Port_UiText(shown.c_str());
    if (text == shown.c_str()) {
        return label;
    }
    std::string& out = ring[next++ % 32];
    out = text;
    if (cut != std::string::npos && full.compare(cut, 3, "###") == 0) {
        out += full.substr(cut);
    } else {
        out += "###" + full;
    }
    return out.c_str();
}

/* About to place something `w` wide: drop to the next row if it won't fit. */
inline void Fit(float w) {
    if (sJoined && Upright() && w > ::ImGui::GetContentRegionAvail().x) {
        ::ImGui::NewLine();
    }
    sJoined = false;
}
inline float TextW(const char* visible) {
    return ::ImGui::CalcTextSize(visible, nullptr, true).x;
}
inline float FrameW(const char* visible) {
    return TextW(visible) + ::ImGui::GetStyle().FramePadding.x * 2.0f;
}
inline float BoxW(const char* visible) {
    return ::ImGui::GetFrameHeight() + ::ImGui::GetStyle().ItemInnerSpacing.x + TextW(visible);
}

inline void SameLine(float offset = 0.0f, float spacing = -1.0f) {
    if (offset > 0.0f && Upright() &&
        ::ImGui::GetItemRectMax().x - ::ImGui::GetWindowPos().x + ::ImGui::GetStyle().ItemSpacing.x > offset) {
        offset = 0.0f; /* the column it lined up with is already taken */
    }
    ::ImGui::SameLine(offset, spacing);
    sJoined = offset == 0.0f;
}
inline void PushTextWrapPos(float pos = 0.0f) {
    ++sWrapDepth;
    ::ImGui::PushTextWrapPos(pos);
}
inline void PopTextWrapPos() {
    --sWrapDepth;
    ::ImGui::PopTextWrapPos();
}

inline void Put(const char* text) {
    const float w = ::ImGui::CalcTextSize(text).x;
    Fit(w);
    const float room = ::ImGui::GetContentRegionAvail().x;
    /* The floor keeps auto-sized windows from wrapping to their own first,
     * still tiny, width. */
    const bool wrap = Upright() && sWrapDepth == 0 && w > room && room > 200.0f;
    if (wrap) {
        ::ImGui::PushTextWrapPos(0.0f);
    }
    ::ImGui::TextUnformatted(text);
    if (wrap) {
        ::ImGui::PopTextWrapPos();
    }
}
/* Format strings are translated as such; a bare "%s" translates its argument. */
inline std::string Format(const char* fmt, va_list args) {
    char buf[2048];
    std::vsnprintf(buf, sizeof(buf), Port_UiText(fmt), args);
    return Port_UiText(buf);
}
#define PICORI_FMT(name) \
    va_list args; \
    va_start(args, fmt); \
    const std::string name = Format(fmt, args); \
    va_end(args)

inline void Text(const char* fmt, ...) IM_FMTARGS(1);
inline void Text(const char* fmt, ...) {
    PICORI_FMT(s);
    Put(s.c_str());
}
inline void TextUnformatted(const char* text) {
    Put(Port_UiText(text));
}
inline void TextColored(const ImVec4& col, const char* fmt, ...) IM_FMTARGS(2);
inline void TextColored(const ImVec4& col, const char* fmt, ...) {
    PICORI_FMT(s);
    ::ImGui::PushStyleColor(ImGuiCol_Text, col);
    Put(s.c_str());
    ::ImGui::PopStyleColor();
}
inline void TextDisabled(const char* fmt, ...) IM_FMTARGS(1);
inline void TextDisabled(const char* fmt, ...) {
    PICORI_FMT(s);
    ::ImGui::PushStyleColor(ImGuiCol_Text, ::ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
    Put(s.c_str());
    ::ImGui::PopStyleColor();
}
inline void TextWrapped(const char* fmt, ...) IM_FMTARGS(1);
inline void TextWrapped(const char* fmt, ...) {
    PICORI_FMT(s);
    sJoined = false;
    ::ImGui::TextWrapped("%s", s.c_str());
}
inline void BulletText(const char* fmt, ...) IM_FMTARGS(1);
inline void BulletText(const char* fmt, ...) {
    PICORI_FMT(s);
    ::ImGui::Bullet();
    ::ImGui::TextWrapped("%s", s.c_str());
}
inline void SetTooltip(const char* fmt, ...) IM_FMTARGS(1);
inline void SetTooltip(const char* fmt, ...) {
    PICORI_FMT(s);
    ::ImGui::SetTooltip("%s", s.c_str());
}
#undef PICORI_FMT

inline void SeparatorText(const char* label) {
    ::ImGui::SeparatorText(L(label));
}
inline ImVec2 CalcTextSize(const char* text) {
    return ::ImGui::CalcTextSize(Port_UiText(text));
}
inline bool Button(const char* label, const ImVec2& size = ImVec2(0, 0)) {
    const char* l = L(label);
    ImVec2 s = size; /* a fixed size is a minimum: translations and touch fonts run bigger */
    if (s.x > 0.0f) {
        s.x = std::max(s.x, FrameW(l));
    }
    if (s.y > 0.0f) {
        s.y = std::max(s.y, ::ImGui::GetFrameHeight());
    }
    Fit(s.x > 0.0f ? s.x : FrameW(l));
    return ::ImGui::Button(l, s);
}
inline bool SmallButton(const char* label) {
    const char* l = L(label);
    Fit(FrameW(l));
    return ::ImGui::SmallButton(l);
}
inline bool Checkbox(const char* label, bool* v) {
    const char* l = L(label);
    Fit(BoxW(l));
    return ::ImGui::Checkbox(l, v);
}
template <typename T, typename V> inline bool CheckboxFlags(const char* label, T* flags, V value) {
    const char* l = L(label);
    Fit(BoxW(l));
    return ::ImGui::CheckboxFlags(l, flags, static_cast<T>(value));
}
template <typename... A> inline bool RadioButton(const char* label, A... a) {
    const char* l = L(label);
    Fit(BoxW(l));
    return ::ImGui::RadioButton(l, a...);
}
template <typename... A> inline bool CollapsingHeader(const char* label, A... a) {
    sJoined = false;
    return ::ImGui::CollapsingHeader(L(label), a...);
}
template <typename... A> inline bool BeginTabItem(const char* label, A... a) {
    return ::ImGui::BeginTabItem(L(label), a...);
}
template <typename... A> inline bool Selectable(const char* label, A... a) {
    return ::ImGui::Selectable(L(label), a...);
}
inline bool MenuItem(const char* label, const char* shortcut = nullptr, bool selected = false, bool enabled = true) {
    return ::ImGui::MenuItem(L(label), shortcut, selected, enabled);
}
inline void OpenPopup(const char* id) {
    ::ImGui::OpenPopup(L(id));
}
template <typename... A> inline bool BeginPopupModal(const char* name, A... a) {
    return ::ImGui::BeginPopupModal(L(name), a...);
}

inline void SetNextItemWidth(float w) {
    if (w > 0.0f && Upright()) {
        w *= 1.5f;
    }
    ::ImGui::SetNextItemWidth(w);
}
/* Fields put their label on the right; on an upright phone a long one goes on
 * its own row above instead. */
inline const char* FieldLabel(const char* label) {
    const char* l = L(label);
    sJoined = false;
    static std::string hidden[8];
    static unsigned next = 0;
    if (!Upright() || TextW(l) + ::ImGui::CalcItemWidth() < ::ImGui::GetContentRegionAvail().x) {
        return l;
    }
    const std::string full(l);
    const float w = std::min(::ImGui::CalcItemWidth(), ::ImGui::GetContentRegionAvail().x);
    Put(full.substr(0, full.find("##")).c_str());
    ::ImGui::SetNextItemWidth(w);
    std::string& out = hidden[next++ % 8];
    const size_t id = full.find("###");
    out = id != std::string::npos ? full.substr(id) : "##" + full;
    return out.c_str();
}
template <typename... A> inline bool SliderFloat(const char* label, A... a) {
    return ::ImGui::SliderFloat(FieldLabel(label), a...);
}
template <typename... A> inline bool SliderInt(const char* label, A... a) {
    return ::ImGui::SliderInt(FieldLabel(label), a...);
}
template <typename... A> inline bool InputText(const char* label, A... a) {
    return ::ImGui::InputText(FieldLabel(label), a...);
}
template <typename... A> inline bool InputTextWithHint(const char* label, const char* hint, A... a) {
    return ::ImGui::InputTextWithHint(FieldLabel(label), Port_UiText(hint), a...);
}
template <typename... A> inline bool InputInt(const char* label, A... a) {
    if (Upright() && sizeof...(a) < 2) { /* room for the number beside the - and + buttons */
        ::ImGui::SetNextItemWidth(std::max(::ImGui::CalcItemWidth(), 300.0f));
    }
    return ::ImGui::InputInt(FieldLabel(label), a...);
}
inline bool BeginCombo(const char* label, const char* preview, ImGuiComboFlags flags = 0) {
    return ::ImGui::BeginCombo(FieldLabel(label), Port_UiText(preview), flags);
}
inline bool Combo(const char* label, int* current, const char* const items[], int count, int maxHeight = -1) {
    (void)maxHeight;
    bool changed = false;
    if (BeginCombo(label, *current >= 0 && *current < count ? items[*current] : "")) {
        for (int i = 0; i < count; ++i) {
            ::ImGui::PushID(i);
            if (::ImGui::Selectable(L(items[i]), i == *current) && i != *current) {
                *current = i;
                changed = true;
            }
            ::ImGui::PopID();
        }
        ::ImGui::EndCombo();
    }
    return changed;
}
inline void TableSetupColumn(const char* label, ImGuiTableColumnFlags flags = 0, float width = 0.0f,
                             ImGuiID id = 0) {
    if (width > 0.0f && (flags & ImGuiTableColumnFlags_WidthFixed) && Upright()) {
        width *= 2.0f; /* these were measured for the desktop font */
    }
    ::ImGui::TableSetupColumn(L(label), flags, width, id);
}
} // namespace PicoriUi

#define ImGui PicoriUi
