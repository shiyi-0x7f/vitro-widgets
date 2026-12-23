// SPDX-License-Identifier: AGPL-3.0-or-later
// Vitro Widgets API 3 / canvas-v1. Windows SDK + C++20, link windowsapp.lib and advapi32.lib.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>

#include <array>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace vitro_widgets {
namespace json = winrt::Windows::Data::Json;
inline std::optional<std::filesystem::path> storage_directory(int argc, wchar_t** argv)
{
    if (argc < 11 || std::wstring_view(argv[9]) != L"--vitro-widget-storage")
        return std::nullopt;
    std::filesystem::path path(argv[10]);
    return path.is_absolute() ? std::optional<std::filesystem::path>(std::move(path)) : std::nullopt;
}

struct MediaSession {
    bool active;
    std::wstring title, artist, app;
};

struct View {
    std::wstring instance, event, state, key;
    int width, height, dpi;
    bool focused;
    int x, y, endX, endY;
    std::wstring menuAction;
    std::optional<std::wstring> localTime;
    std::optional<MediaSession> media;
};

struct Box {
    double x, y, width, height;
};

struct Frame {
    std::wstring state;
    int durationMs = 0, nextMs = 0;

    struct MenuItem {
        std::wstring id, label;
        bool enabled = true;
        std::vector<MenuItem> children;
    };

    void menu(std::vector<MenuItem> entries) { menu_items = std::move(entries); }

    void rect(Box box, unsigned rgb, double radius = 0, std::optional<Box> from = {})
    {
        add(box, rgb, radius, nullptr, from);
    }
    void text(Box box, std::wstring_view label, unsigned rgb, double size, std::optional<Box> from = {})
    {
        const winrt::hstring value(label);
        add(box, rgb, size, &value, from);
    }
    json::JsonObject values() const
    {
        json::JsonObject frame, result;
        frame.SetNamedValue(L"items", items);
        frame.SetNamedValue(L"nextMs", json::JsonValue::CreateNumberValue(nextMs));
        frame.SetNamedValue(L"durationMs", json::JsonValue::CreateNumberValue(durationMs));
        if (!menu_items.empty()) {
            json::JsonArray menu;
            for (const auto& item : menu_items)
                append_menu(menu, item);
            result.SetNamedValue(L"menu", json::JsonValue::CreateStringValue(menu.Stringify()));
        }
        result.SetNamedValue(L"frame", json::JsonValue::CreateStringValue(frame.Stringify()));
        result.SetNamedValue(L"state", json::JsonValue::CreateStringValue(state));
        return result;
    }

private:
    json::JsonArray items;
    std::vector<MenuItem> menu_items;
    static void append_menu(json::JsonArray& target, const MenuItem& item)
    {
        json::JsonObject object;
        object.SetNamedValue(L"id", json::JsonValue::CreateStringValue(item.id));
        object.SetNamedValue(L"label", json::JsonValue::CreateStringValue(item.label));
        object.SetNamedValue(L"enabled", json::JsonValue::CreateBooleanValue(item.enabled));
        if (!item.children.empty()) {
            json::JsonArray children;
            for (const auto& child : item.children)
                append_menu(children, child);
            object.SetNamedValue(L"children", children);
        }
        target.Append(object);
    }
    void add(Box box, unsigned rgb, double size, const winrt::hstring* label, std::optional<Box> from)
    {
        json::JsonArray a;
        a.Append(json::JsonValue::CreateStringValue(label ? L"text" : L"rect"));
        for (double n : {box.x, box.y, box.width, box.height, double(rgb), size})
            a.Append(json::JsonValue::CreateNumberValue(n));
        if (label)
            a.Append(json::JsonValue::CreateStringValue(*label));
        if (from)
            for (double n : {from->x, from->y, from->width, from->height})
                a.Append(json::JsonValue::CreateNumberValue(n));
        items.Append(a);
    }
};

namespace detail {
inline constexpr DWORD limit = 256 * 1024;

inline winrt::handle open_channel(const wchar_t* name, DWORD parent)
{
    if (!std::wstring_view(name).starts_with(LR"(\\.\pipe\shiyi0x7f.Vitro.WidgetPlugin.)") || !parent)
        throw std::invalid_argument("invalid channel");
    HANDLE token = nullptr;
    winrt::check_bool(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token));
    winrt::handle owner(token);
    std::vector<unsigned char> user(sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE);
    DWORD bytes = 0;
    winrt::check_bool(GetTokenInformation(token, TokenUser, user.data(), DWORD(user.size()), &bytes));
    LPWSTR sid = nullptr;
    winrt::check_bool(ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(user.data())->User.Sid, &sid));
    const std::wstring acl = std::wstring(L"D:P(A;;GA;;;") + sid + L")";
    LocalFree(sid);
    SECURITY_ATTRIBUTES sa{sizeof(sa)};
    winrt::check_bool(ConvertStringSecurityDescriptorToSecurityDescriptorW(acl.c_str(), SDDL_REVISION_1, &sa.lpSecurityDescriptor, nullptr));
    HANDLE pipe = CreateNamedPipeW(name, PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                   PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_REJECT_REMOTE_CLIENTS, 1, limit, limit, 0, &sa);
    LocalFree(sa.lpSecurityDescriptor);
    if (pipe == INVALID_HANDLE_VALUE)
        throw std::runtime_error("pipe unavailable");
    winrt::handle channel(pipe);
    if (!ConnectNamedPipe(pipe, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED)
        winrt::throw_last_error();
    ULONG client = 0;
    if (!GetNamedPipeClientProcessId(pipe, &client) || client != parent)
        throw std::runtime_error("unexpected peer");
    return channel;
}

inline View read_view(const json::JsonObject& request)
{
    const auto values = request.GetNamedObject(L"values");
    const auto get = [&](const wchar_t* key) { return std::wstring(values.GetNamedString(key)); };
    const auto number = [&](const wchar_t* key) { return std::stoi(get(key)); };
    View view{std::wstring(request.GetNamedString(L"instanceId")), get(L"event"), get(L"state"),
            get(L"event") == L"menu" ? L"" : get(L"key"),
            number(L"width"), number(L"height"), number(L"dpi"), get(L"focused") == L"1",
            number(L"x"), number(L"y"), number(L"endX"), number(L"endY"),
            get(L"event") == L"menu" ? get(L"menuAction") : L""};
    if (values.HasKey(L"open.clock.iso"))
        view.localTime = get(L"open.clock.iso");
    if (values.HasKey(L"open.media.active"))
        view.media = MediaSession{get(L"open.media.active") == L"1", get(L"open.media.title"),
                                  get(L"open.media.artist"), get(L"open.media.app")};
    return view;
}
} // namespace detail

// Callback owns the application logic. Keep all durable state in Frame::state.
inline int run(int argc, wchar_t** argv, Frame (*render)(const View&)) try
{
    if (argc < 9 || std::wstring_view(argv[1]) != L"--vitro-widget-plugin" ||
        std::wstring_view(argv[5]) != L"--generation" || std::wstring_view(argv[7]) != L"--parent-pid")
        return 2;
    winrt::init_apartment();
    auto pipe = detail::open_channel(argv[2], std::stoul(argv[8]));
    const auto generation = std::stoull(argv[6]);
    std::vector<char> buffer(detail::limit);
    bool ready = false;
    for (;;) {
        DWORD count = 0;
        if (!ReadFile(pipe.get(), buffer.data(), DWORD(buffer.size()), &count, nullptr) || !count)
            return 3;
        auto request = json::JsonObject::Parse(winrt::to_hstring(std::string_view(buffer.data(), count)));
        if (request.GetNamedNumber(L"protocol") != 1 || request.GetNamedString(L"packageId") != argv[3] ||
            request.GetNamedNumber(L"generation") != double(generation))
            return 4;
        const auto type = request.GetNamedString(L"type");
        const bool shutdown = type == L"shutdown";
        if (!ready && type == L"hello") {
            ready = true;
            request.SetNamedValue(L"type", json::JsonValue::CreateStringValue(L"ready"));
        } else if (ready && (shutdown || (type == L"action" && request.GetNamedString(L"action") == L"canvas.v1"))) {
            if (!shutdown)
                request.SetNamedValue(L"values", render(detail::read_view(request)).values());
            request.SetNamedValue(L"type", json::JsonValue::CreateStringValue(L"ack"));
        } else {
            return 5;
        }
        const auto bytes = winrt::to_string(request.Stringify());
        if (bytes.size() > detail::limit || !WriteFile(pipe.get(), bytes.data(), DWORD(bytes.size()), &count, nullptr) || count != bytes.size())
            return 6;
        if (shutdown) {
            FlushFileBuffers(pipe.get());
            return 0;
        }
    }
} catch (const winrt::hresult_error&) {
    return 7;
} catch (const std::exception&) {
    return 8;
}
} // namespace vitro_widgets
