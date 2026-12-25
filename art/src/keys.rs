//! The keys a player can bind, by the game's own key id (its 267-name table: DirectInput scan codes,
//! then the mouse from 0x100). Ids whose name in that table is a bare number (`.54.`) have no key.

pub enum Cap {
    Text(&'static str),
    /// Arrow glyph, as clockwise degrees from pointing right.
    Arrow(i32),
    /// Mouse button by number, 1 to 8.
    Mouse(u8),
    /// Wheel: up, down.
    Wheel(bool, bool),
}
use Cap::*;

pub const KEYS: &[(u16, Cap)] = &[
    (0x01, Text("ESC")), (0x02, Text("1")), (0x03, Text("2")), (0x04, Text("3")), (0x05, Text("4")),
    (0x06, Text("5")), (0x07, Text("6")), (0x08, Text("7")), (0x09, Text("8")), (0x0a, Text("9")),
    (0x0b, Text("0")), (0x0c, Text("-")), (0x0d, Text("=")), (0x0e, Text("BKSP")), (0x0f, Text("TAB")),
    (0x10, Text("Q")), (0x11, Text("W")), (0x12, Text("E")), (0x13, Text("R")), (0x14, Text("T")),
    (0x15, Text("Y")), (0x16, Text("U")), (0x17, Text("I")), (0x18, Text("O")), (0x19, Text("P")),
    (0x1a, Text("[")), (0x1b, Text("]")), (0x1c, Text("ENTER")), (0x1d, Text("L CTRL")),
    (0x1e, Text("A")), (0x1f, Text("S")), (0x20, Text("D")), (0x21, Text("F")), (0x22, Text("G")),
    (0x23, Text("H")), (0x24, Text("J")), (0x25, Text("K")), (0x26, Text("L")), (0x27, Text(";")),
    (0x28, Text("'")), (0x29, Text("`")), (0x2a, Text("L SHIFT")), (0x2b, Text("\\")),
    (0x2c, Text("Z")), (0x2d, Text("X")), (0x2e, Text("C")), (0x2f, Text("V")), (0x30, Text("B")),
    (0x31, Text("N")), (0x32, Text("M")), (0x33, Text(",")), (0x34, Text(".")), (0x35, Text("/")),
    (0x36, Text("R SHIFT")), (0x37, Text("NUM *")), (0x38, Text("L ALT")), (0x39, Text("SPACE")),
    (0x3a, Text("CAPS")), (0x3b, Text("F1")), (0x3c, Text("F2")), (0x3d, Text("F3")),
    (0x3e, Text("F4")), (0x3f, Text("F5")), (0x40, Text("F6")), (0x41, Text("F7")),
    (0x42, Text("F8")), (0x43, Text("F9")), (0x44, Text("F10")), (0x45, Text("NUM LK")),
    (0x46, Text("SCR LK")), (0x47, Text("NUM 7")), (0x48, Text("NUM 8")), (0x49, Text("NUM 9")),
    (0x4a, Text("NUM -")), (0x4b, Text("NUM 4")), (0x4c, Text("NUM 5")), (0x4d, Text("NUM 6")),
    (0x4e, Text("NUM +")), (0x4f, Text("NUM 1")), (0x50, Text("NUM 2")), (0x51, Text("NUM 3")),
    (0x52, Text("NUM 0")), (0x53, Text("NUM .")), (0x57, Text("F11")), (0x58, Text("F12")),
    (0x64, Text("F13")), (0x65, Text("F14")), (0x66, Text("F15")), (0x70, Text("KANA")),
    (0x79, Text("CONV")), (0x7b, Text("NCONV")), (0x7d, Text("YEN")), (0x8d, Text("NUM =")),
    (0x90, Text("PREV")), (0x91, Text("@")), (0x92, Text(":")), (0x93, Text("_")),
    (0x94, Text("KANJI")), (0x95, Text("STOP")), (0x96, Text("AX")), (0x99, Text("NEXT")),
    (0x9c, Text("NUM ENT")), (0x9d, Text("R CTRL")), (0xa0, Text("MUTE")), (0xa1, Text("CALC")),
    (0xa2, Text("PLAY")), (0xa4, Text("M STOP")), (0xae, Text("VOL -")), (0xb0, Text("VOL +")),
    (0xb2, Text("WEB")), (0xb3, Text("NUM ,")), (0xb5, Text("NUM /")), (0xb7, Text("PRT SC")),
    (0xb8, Text("R ALT")), (0xc5, Text("PAUSE")), (0xc7, Text("HOME")), (0xc8, Arrow(-90)),
    (0xc9, Text("PG UP")), (0xcb, Arrow(180)), (0xcd, Arrow(0)), (0xcf, Text("END")),
    (0xd0, Arrow(90)), (0xd1, Text("PG DN")), (0xd2, Text("INS")), (0xd3, Text("DEL")),
    (0xdb, Text("L WIN")), (0xdc, Text("R WIN")), (0xdd, Text("MENU")), (0xde, Text("POWER")),
    (0xdf, Text("SLEEP")), (0xe3, Text("WAKE")), (0xe5, Text("SEARCH")), (0xe6, Text("FAV")),
    (0xe7, Text("REFR")), (0xe8, Text("W STOP")), (0xe9, Text("FWD")), (0xea, Text("BACK")),
    (0xeb, Text("MY PC")), (0xec, Text("MAIL")), (0xed, Text("MEDIA")),
    (0x100, Mouse(1)), (0x101, Mouse(2)), (0x102, Mouse(3)), (0x103, Mouse(4)), (0x104, Mouse(5)),
    (0x105, Mouse(6)), (0x106, Mouse(7)), (0x107, Mouse(8)), (0x108, Wheel(true, false)),
    (0x109, Wheel(false, true)), (0x10a, Wheel(true, true)),
];
