#include "hid_keycodes.h"
#include <ctype.h>

/**
 * @brief Convert character to HID keycode
 */
uint8_t hid_keycode_from_char(char c)
{
    if (c >= 'a' && c <= 'z') {
        return HID_KEY_A + (c - 'a');
    }
    if (c >= 'A' && c <= 'Z') {
        return HID_KEY_A + (tolower(c) - 'a');
    }
    if (c >= '1' && c <= '9') {
        return HID_KEY_1 + (c - '1');
    }
    if (c == '0') {
        return HID_KEY_0;
    }
    if (c == ' ') {
        return HID_KEY_SPACE;
    }
    if (c == '\n' || c == '\r') {
        return HID_KEY_ENTER;
    }
    if (c == '\b') {
        return HID_KEY_BACKSPACE;
    }
    if (c == '\t') {
        return HID_KEY_TAB;
    }
    if (c == '-') {
        return HID_KEY_MINUS;
    }
    if (c == '=') {
        return HID_KEY_EQUAL;
    }
    if (c == '[') {
        return HID_KEY_LEFTBRACE;
    }
    if (c == ']') {
        return HID_KEY_RIGHTBRACE;
    }
    if (c == '\\') {
        return HID_KEY_BACKSLASH;
    }
    if (c == ';') {
        return HID_KEY_SEMICOLON;
    }
    if (c == '\'') {
        return HID_KEY_APOSTROPHE;
    }
    if (c == '`') {
        return HID_KEY_GRAVE;
    }
    if (c == ',') {
        return HID_KEY_COMMA;
    }
    if (c == '.') {
        return HID_KEY_DOT;
    }
    if (c == '/') {
        return HID_KEY_SLASH;
    }

    return HID_KEY_NONE;
}

/**
 * @brief Convert HID keycode to character
 */
char hid_keycode_to_char(uint8_t keycode)
{
    if (keycode >= HID_KEY_A && keycode <= HID_KEY_Z) {
        return 'a' + (keycode - HID_KEY_A);
    }
    if (keycode >= HID_KEY_1 && keycode <= HID_KEY_9) {
        return '1' + (keycode - HID_KEY_1);
    }
    if (keycode == HID_KEY_0) {
        return '0';
    }
    if (keycode == HID_KEY_SPACE) {
        return ' ';
    }
    if (keycode == HID_KEY_ENTER) {
        return '\n';
    }
    if (keycode == HID_KEY_MINUS) {
        return '-';
    }
    if (keycode == HID_KEY_EQUAL) {
        return '=';
    }
    if (keycode == HID_KEY_LEFTBRACE) {
        return '[';
    }
    if (keycode == HID_KEY_RIGHTBRACE) {
        return ']';
    }
    if (keycode == HID_KEY_BACKSLASH) {
        return '\\';
    }
    if (keycode == HID_KEY_SEMICOLON) {
        return ';';
    }
    if (keycode == HID_KEY_APOSTROPHE) {
        return '\'';
    }
    if (keycode == HID_KEY_GRAVE) {
        return '`';
    }
    if (keycode == HID_KEY_COMMA) {
        return ',';
    }
    if (keycode == HID_KEY_DOT) {
        return '.';
    }
    if (keycode == HID_KEY_SLASH) {
        return '/';
    }

    return 0;
}

