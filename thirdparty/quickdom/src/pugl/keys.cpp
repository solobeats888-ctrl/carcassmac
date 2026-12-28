// Copyright 2026 Ian Karlsson
#include "pugl/keys.h"

#include <cctype>
#include <string_view>

#include <cstring>

#include <pugl/pugl.h>

namespace qdom::pugl
{

namespace
{

struct Named
{
	uint32_t key;
	const char *name;
};

constexpr Named NAMES[] = {
	{ PUGL_KEY_BACKSPACE, "Backspace" }, { PUGL_KEY_TAB, "Tab" }, { PUGL_KEY_ENTER, "Enter" },
	{ PUGL_KEY_ESCAPE, "Escape" }, { PUGL_KEY_DELETE, "Delete" }, { PUGL_KEY_PAGE_UP, "PageUp" },
	{ PUGL_KEY_PAGE_DOWN, "PageDown" }, { PUGL_KEY_END, "End" }, { PUGL_KEY_HOME, "Home" },
	{ PUGL_KEY_LEFT, "ArrowLeft" }, { PUGL_KEY_UP, "ArrowUp" }, { PUGL_KEY_RIGHT, "ArrowRight" },
	{ PUGL_KEY_DOWN, "ArrowDown" }, { PUGL_KEY_PRINT_SCREEN, "PrintScreen" }, { PUGL_KEY_INSERT, "Insert" },
	{ PUGL_KEY_PAUSE, "Pause" }, { PUGL_KEY_MENU, "ContextMenu" }, { PUGL_KEY_NUM_LOCK, "NumLock" },
	{ PUGL_KEY_SCROLL_LOCK, "ScrollLock" }, { PUGL_KEY_CAPS_LOCK, "CapsLock" }, { PUGL_KEY_SHIFT_L, "Shift" },
	{ PUGL_KEY_SHIFT_R, "Shift" }, { PUGL_KEY_CTRL_L, "Control" }, { PUGL_KEY_CTRL_R, "Control" },
	{ PUGL_KEY_ALT_L, "Alt" }, { PUGL_KEY_ALT_R, "Alt" }, { PUGL_KEY_SUPER_L, "Meta" }, { PUGL_KEY_SUPER_R, "Meta" },
	// the keypad: its digits and signs with Num Lock on, its moves with it off
	{ PUGL_KEY_PAD_0, "0" }, { PUGL_KEY_PAD_1, "1" }, { PUGL_KEY_PAD_2, "2" }, { PUGL_KEY_PAD_3, "3" },
	{ PUGL_KEY_PAD_4, "4" }, { PUGL_KEY_PAD_5, "5" }, { PUGL_KEY_PAD_6, "6" }, { PUGL_KEY_PAD_7, "7" },
	{ PUGL_KEY_PAD_8, "8" }, { PUGL_KEY_PAD_9, "9" }, { PUGL_KEY_PAD_ENTER, "Enter" },
	{ PUGL_KEY_PAD_PAGE_UP, "PageUp" }, { PUGL_KEY_PAD_PAGE_DOWN, "PageDown" }, { PUGL_KEY_PAD_END, "End" },
	{ PUGL_KEY_PAD_HOME, "Home" }, { PUGL_KEY_PAD_LEFT, "ArrowLeft" }, { PUGL_KEY_PAD_UP, "ArrowUp" },
	{ PUGL_KEY_PAD_RIGHT, "ArrowRight" }, { PUGL_KEY_PAD_DOWN, "ArrowDown" }, { PUGL_KEY_PAD_CLEAR, "Clear" },
	{ PUGL_KEY_PAD_INSERT, "Insert" }, { PUGL_KEY_PAD_DELETE, "Delete" }, { PUGL_KEY_PAD_EQUAL, "=" },
	{ PUGL_KEY_PAD_MULTIPLY, "*" }, { PUGL_KEY_PAD_ADD, "+" }, { PUGL_KEY_PAD_SEPARATOR, "," },
	{ PUGL_KEY_PAD_SUBTRACT, "-" }, { PUGL_KEY_PAD_DECIMAL, "." }, { PUGL_KEY_PAD_DIVIDE, "/" },
};

// the codes by evdev's numbers (X11's key code less 8), the US keyboard's places
constexpr const char *CODES[128] = {
	nullptr, "Escape", "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9",
	"Digit0", "Minus", "Equal", "Backspace", "Tab", "KeyQ", "KeyW", "KeyE", "KeyR", "KeyT", "KeyY", "KeyU", "KeyI",
	"KeyO", "KeyP", "BracketLeft", "BracketRight", "Enter", "ControlLeft", "KeyA", "KeyS", "KeyD", "KeyF", "KeyG",
	"KeyH", "KeyJ", "KeyK", "KeyL", "Semicolon", "Quote", "Backquote", "ShiftLeft", "Backslash", "KeyZ", "KeyX",
	"KeyC", "KeyV", "KeyB", "KeyN", "KeyM", "Comma", "Period", "Slash", "ShiftRight", "NumpadMultiply", "AltLeft",
	"Space", "CapsLock", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "NumLock", "ScrollLock",
	"Numpad7", "Numpad8", "Numpad9", "NumpadSubtract", "Numpad4", "Numpad5", "Numpad6", "NumpadAdd", "Numpad1",
	"Numpad2", "Numpad3", "Numpad0", "NumpadDecimal", nullptr, nullptr, "IntlBackslash", "F11", "F12", nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "NumpadEnter", "ControlRight", "NumpadDivide",
	"PrintScreen", "AltRight", nullptr, "Home", "ArrowUp", "PageUp", "ArrowLeft", "ArrowRight", "End", "ArrowDown",
	"PageDown", "Insert", "Delete", nullptr, nullptr, nullptr, nullptr, nullptr, "NumpadEqual", nullptr, "Pause",
	nullptr, "NumpadComma", nullptr, nullptr, nullptr, "MetaLeft", "MetaRight", "ContextMenu",
};

void utf8(uint32_t c, std::string &out)
{
	if (c < 0x80)
		out += char(c);
	else if (c < 0x800)
	{
		out += char(0xc0 | c >> 6);
		out += char(0x80 | (c & 0x3f));
	}
	else if (c < 0x10000)
	{
		out += char(0xe0 | c >> 12);
		out += char(0x80 | (c >> 6 & 0x3f));
		out += char(0x80 | (c & 0x3f));
	}
	else
	{
		out += char(0xf0 | c >> 18);
		out += char(0x80 | (c >> 12 & 0x3f));
		out += char(0x80 | (c >> 6 & 0x3f));
		out += char(0x80 | (c & 0x3f));
	}
}

} // namespace

bool is_character(uint32_t key)
{
	return key >= 0x20 && key != PUGL_KEY_DELETE && (key < 0xe000 || key >= 0xf900) && key < 0x110000;
}

std::string key_name(uint32_t key, bool shift)
{
	for (const Named &n : NAMES)
		if (n.key == key)
			return n.name;
	if (key == PUGL_KEY_SPACE)
		return " ";
	if (key >= PUGL_KEY_F1 && key <= PUGL_KEY_F12)
		return "F" + std::to_string(key - PUGL_KEY_F1 + 1);
	if (!is_character(key))
		return {};
	if (shift && key >= 'a' && key <= 'z')
		key -= 'a' - 'A';
	std::string out;
	utf8(key, out);
	return out;
}

const char *scan_code(uint32_t scancode, uint32_t key)
{
	// the keys that share a scan code with a keypad key and differ in an extended prefix PUGL does not pass on
	switch (key)
	{
	case PUGL_KEY_PAD_ENTER: return "NumpadEnter";
	case PUGL_KEY_PAD_DIVIDE: return "NumpadDivide";
	case PUGL_KEY_CTRL_R: return "ControlRight";
	case PUGL_KEY_ALT_R: return "AltRight";
	case PUGL_KEY_SUPER_L: return "MetaLeft";
	case PUGL_KEY_SUPER_R: return "MetaRight";
	case PUGL_KEY_MENU: return "ContextMenu";
	case PUGL_KEY_PRINT_SCREEN: return "PrintScreen";
	case PUGL_KEY_PAUSE: return "Pause";
	case PUGL_KEY_HOME: return "Home";
	case PUGL_KEY_END: return "End";
	case PUGL_KEY_PAGE_UP: return "PageUp";
	case PUGL_KEY_PAGE_DOWN: return "PageDown";
	case PUGL_KEY_UP: return "ArrowUp";
	case PUGL_KEY_DOWN: return "ArrowDown";
	case PUGL_KEY_LEFT: return "ArrowLeft";
	case PUGL_KEY_RIGHT: return "ArrowRight";
	case PUGL_KEY_INSERT: return "Insert";
	case PUGL_KEY_DELETE: return "Delete";
	default: break;
	}
	return scancode < 128 ? CODES[scancode] : nullptr;
}

const char *key_code(uint32_t keycode, uint32_t key)
{
#if defined(_WIN32)
	return scan_code(keycode, key);
#elif defined(__APPLE__)
	// macOS' virtual key codes, by the key's place on a US keyboard
	switch (keycode)
	{
	case 0: return "KeyA";
	case 1: return "KeyS";
	case 2: return "KeyD";
	case 3: return "KeyF";
	case 4: return "KeyH";
	case 5: return "KeyG";
	case 6: return "KeyZ";
	case 7: return "KeyX";
	case 8: return "KeyC";
	case 9: return "KeyV";
	case 10: return "IntlBackslash";
	case 11: return "KeyB";
	case 12: return "KeyQ";
	case 13: return "KeyW";
	case 14: return "KeyE";
	case 15: return "KeyR";
	case 16: return "KeyY";
	case 17: return "KeyT";
	case 18: return "Digit1";
	case 19: return "Digit2";
	case 20: return "Digit3";
	case 21: return "Digit4";
	case 22: return "Digit6";
	case 23: return "Digit5";
	case 24: return "Equal";
	case 25: return "Digit9";
	case 26: return "Digit7";
	case 27: return "Minus";
	case 28: return "Digit8";
	case 29: return "Digit0";
	case 30: return "BracketRight";
	case 31: return "KeyO";
	case 32: return "KeyU";
	case 33: return "BracketLeft";
	case 34: return "KeyI";
	case 35: return "KeyP";
	case 36: return "Enter";
	case 37: return "KeyL";
	case 38: return "KeyJ";
	case 39: return "Quote";
	case 40: return "KeyK";
	case 41: return "Semicolon";
	case 42: return "Backslash";
	case 43: return "Comma";
	case 44: return "Slash";
	case 45: return "KeyN";
	case 46: return "KeyM";
	case 47: return "Period";
	case 48: return "Tab";
	case 49: return "Space";
	case 50: return "Backquote";
	case 51: return "Backspace";
	case 53: return "Escape";
	case 54: return "MetaRight";
	case 55: return "MetaLeft";
	case 56: return "ShiftLeft";
	case 57: return "CapsLock";
	case 58: return "AltLeft";
	case 59: return "ControlLeft";
	case 60: return "ShiftRight";
	case 61: return "AltRight";
	case 62: return "ControlRight";
	case 65: return "NumpadDecimal";
	case 67: return "NumpadMultiply";
	case 69: return "NumpadAdd";
	case 71: return "NumLock";
	case 75: return "NumpadDivide";
	case 76: return "NumpadEnter";
	case 78: return "NumpadSubtract";
	case 81: return "NumpadEqual";
	case 82: return "Numpad0";
	case 83: return "Numpad1";
	case 84: return "Numpad2";
	case 85: return "Numpad3";
	case 86: return "Numpad4";
	case 87: return "Numpad5";
	case 88: return "Numpad6";
	case 89: return "Numpad7";
	case 91: return "Numpad8";
	case 92: return "Numpad9";
	case 96: return "F5";
	case 97: return "F6";
	case 98: return "F7";
	case 99: return "F3";
	case 100: return "F8";
	case 101: return "F9";
	case 103: return "F11";
	case 109: return "F10";
	case 111: return "F12";
	case 114: return "Insert";
	case 115: return "Home";
	case 116: return "PageUp";
	case 117: return "Delete";
	case 118: return "F4";
	case 119: return "End";
	case 120: return "F2";
	case 121: return "PageDown";
	case 122: return "F1";
	case 123: return "ArrowLeft";
	case 124: return "ArrowRight";
	case 125: return "ArrowDown";
	case 126: return "ArrowUp";
	default: return nullptr;
	}
#else
	return keycode >= 8 && keycode - 8 < 128 ? CODES[keycode - 8] : nullptr;
#endif
}

int cursor_shape(const std::string &name)
{
	static constexpr struct
	{
		const char *name;
		PuglCursor shape;
	} SHAPES[] = {
		{ "pointer", PUGL_CURSOR_HAND }, { "grab", PUGL_CURSOR_HAND }, { "grabbing", PUGL_CURSOR_HAND },
		{ "text", PUGL_CURSOR_CARET }, { "vertical-text", PUGL_CURSOR_CARET }, { "crosshair", PUGL_CURSOR_CROSSHAIR },
		{ "cell", PUGL_CURSOR_CROSSHAIR }, { "not-allowed", PUGL_CURSOR_NO }, { "no-drop", PUGL_CURSOR_NO },
		{ "ew-resize", PUGL_CURSOR_LEFT_RIGHT }, { "col-resize", PUGL_CURSOR_LEFT_RIGHT },
		{ "e-resize", PUGL_CURSOR_LEFT_RIGHT }, { "w-resize", PUGL_CURSOR_LEFT_RIGHT },
		{ "ns-resize", PUGL_CURSOR_UP_DOWN }, { "row-resize", PUGL_CURSOR_UP_DOWN },
		{ "n-resize", PUGL_CURSOR_UP_DOWN }, { "s-resize", PUGL_CURSOR_UP_DOWN },
		{ "nwse-resize", PUGL_CURSOR_UP_LEFT_DOWN_RIGHT }, { "nw-resize", PUGL_CURSOR_UP_LEFT_DOWN_RIGHT },
		{ "se-resize", PUGL_CURSOR_UP_LEFT_DOWN_RIGHT }, { "nesw-resize", PUGL_CURSOR_UP_RIGHT_DOWN_LEFT },
		{ "ne-resize", PUGL_CURSOR_UP_RIGHT_DOWN_LEFT }, { "sw-resize", PUGL_CURSOR_UP_RIGHT_DOWN_LEFT },
		{ "move", PUGL_CURSOR_ALL_SCROLL }, { "all-scroll", PUGL_CURSOR_ALL_SCROLL },
	};
	for (const auto &s : SHAPES)
		if (name == s.name)
			return s.shape;
	return PUGL_CURSOR_ARROW;
}

std::vector<std::string> uri_paths(const char *text, size_t length)
{
	std::vector<std::string> out;
	std::string_view rest(text, length);
	while (!rest.empty())
	{
		const size_t end = rest.find_first_of("\r\n");
		std::string_view line = rest.substr(0, end);
		rest = end == std::string_view::npos ? std::string_view() : rest.substr(end + 1);
		if (line.empty() || line[0] == '#' || line.substr(0, 7) != "file://")
			continue;
		line.remove_prefix(7);
		// file://host/path: the path from its first slash
		const size_t slash = line.find('/');
		if (slash == std::string_view::npos)
			continue;
		line.remove_prefix(slash);
		std::string path;
		for (size_t i = 0; i < line.size(); i++)
			if (line[i] == '%' && i + 2 < line.size() && isxdigit((unsigned char)line[i + 1]) && isxdigit((unsigned char)line[i + 2]))
			{
				path += char(std::stoi(std::string(line.substr(i + 1, 2)), nullptr, 16));
				i += 2;
			}
			else
				path += line[i];
		// file:///C:/dir: Windows' drive letter without the slash before it
		if (path.size() > 2 && path[0] == '/' && isalpha((unsigned char)path[1]) && path[2] == ':')
			path.erase(0, 1);
		out.push_back(path);
	}
	return out;
}

} // namespace qdom::pugl
