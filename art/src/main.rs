//! Draws every prompt icon and writes the two lists that name them.
//!
//! `cargo run --release` in this folder writes `../src/icons/*.png`, the `add_texture` rows of
//! `../manifest.yaml` (between its `icons` markers), `../native/src/key_icons.h` and `text_icons.h`.
//!
//! A button texture is two 128x64 frames, one above the other (raised, pressed) in 128x128; a stick
//! texture is three 116x128 frames in 512x128. Both are drawn at twice that, since the game stretches
//! its 640-wide UI over the whole screen.
//!
//! `qti_*` are the same drawings for a line of text: the first frame alone, cropped and stretched to fill
//! a square texture, since the game draws a whole texture there. `text_icons.h` has their real widths.
mod draw;
mod keys;

use draw::*;
use resvg::{tiny_skia, usvg};
use std::{fmt::Write as _, fs, path::Path, sync::Arc};

const SCALE: f32 = 2.0;
const DIRS: [&str; 4] = ["left", "right", "down", "up"];

struct Icon { name: String, stick: bool, frames: Vec<String> }

fn button(name: impl Into<String>, f: impl Fn(bool) -> String) -> Icon {
    Icon { name: name.into(), stick: false, frames: vec![f(false), f(true)] }
}
fn stick_icon(name: String, label: &str, cap: Cap3, dir: usize) -> Icon {
    Icon { name, stick: true, frames: (0..3).map(|f| stick(label, cap, dir, f)).collect() }
}

fn icons() -> Vec<Icon> {
    let mut v = Vec::new();
    for (id, cap) in keys::KEYS {
        v.push(button(format!("qte_key_{id:03x}"), |p| key(cap, p)));
    }
    v.push(button("qte_unbound", unbound));

    for (n, l, face, side) in [
        ("a", "A", "#5f9e2f", "#345c16"), ("b", "B", "#c8332b", "#74170f"),
        ("x", "X", "#2f62c4", "#15347a"), ("y", "Y", "#e0a31f", "#83590a"),
    ] {
        v.push(button(format!("qte_xbox_{n}"), |p| letter(l, face, side, p)));
    }
    for (n, d, c) in [
        ("cross", "M-10-9L10 9M10-9L-10 9", "#7fb0f5"),
        ("circle", "M11.5 0A11.5 11 0 1 1-11.5 0A11.5 11 0 1 1 11.5 0Z", "#ff6a5e"),
        ("square", "M-10-9.5H10V9.5H-10Z", "#f29ad0"),
        ("triangle", "M0-12L12.5 8.5H-12.5Z", "#4fd6ac"),
    ] {
        v.push(button(format!("qte_ps_{n}"), |p| shape(d, c, p)));
    }
    for (n, l, trig) in [
        ("xbox_lb", "LB", false), ("xbox_rb", "RB", false), ("xbox_lt", "LT", true), ("xbox_rt", "RT", true),
        ("xbox_back", "BACK", false), ("xbox_start", "START", false), ("xbox_ls", "LS", false), ("xbox_rs", "RS", false),
        ("xbox_guide", "GUIDE", false),
        ("ps_l1", "L1", false), ("ps_r1", "R1", false), ("ps_l2", "L2", true), ("ps_r2", "R2", true),
        ("ps_share", "SHARE", false), ("ps_options", "OPTIONS", false), ("ps_l3", "L3", false), ("ps_r3", "R3", false),
        ("ps_home", "PS", false), ("ps_touchpad", "TOUCH", false),
    ] {
        v.push(button(format!("qte_{n}"), |p| bar(l, trig, p)));
    }
    for (d, dir) in DIRS.iter().enumerate() {
        v.push(button(format!("qte_pad_dpad_{dir}"), |p| dpad(d, p)));
        for (set, cap) in [("ps", Cap3::Smooth), ("xbox", Cap3::Knurled)] {
            v.push(stick_icon(format!("qte_{set}_ls_{dir}"), "L", cap, d));
            v.push(stick_icon(format!("qte_{set}_rs_{dir}"), "R", cap, d));
        }
        // The game's "Other Left Stick" and "Other Right Stick": axes past the first two sticks.
        v.push(stick_icon(format!("qte_pad_axis3_{dir}"), "3", Cap3::Smooth, d));
        v.push(stick_icon(format!("qte_pad_axis4_{dir}"), "4", Cap3::Smooth, d));
    }
    for n in 1..=33 {
        v.push(button(format!("qte_pad_button_{n}"), |p| numbered(n, p)));
    }
    v
}

fn render(icon: &Icon, seed: usize, opt: &usvg::Options) -> tiny_skia::Pixmap {
    let (w, h, fw, fh) = if icon.stick { (512, 128, 116, 128) } else { (128, 128, 128, 64) };
    let mut pm = tiny_skia::Pixmap::new((w as f32 * SCALE) as u32, (h as f32 * SCALE) as u32).unwrap();
    for (i, f) in icon.frames.iter().enumerate() {
        let svg = format!(r#"<svg xmlns="http://www.w3.org/2000/svg" width="{fw}" height="{fh}" viewBox="0 0 {fw} {fh}">{}{f}</svg>"#, defs(seed));
        let tree = usvg::Tree::from_str(&svg, opt).unwrap_or_else(|e| panic!("{}: {e}\n{svg}", icon.name));
        let (x, y) = if icon.stick { (i * fw, 0) } else { (0, i * fh) };
        // A frame is drawn on its own, so nothing spills into its neighbour.
        let mut one = tiny_skia::Pixmap::new((fw as f32 * SCALE) as u32, (fh as f32 * SCALE) as u32).unwrap();
        resvg::render(&tree, tiny_skia::Transform::from_scale(SCALE, SCALE), &mut one.as_mut());
        pm.draw_pixmap((x as f32 * SCALE) as i32, (y as f32 * SCALE) as i32, one.as_ref(), &Default::default(), Default::default(), None);
    }
    pm
}

const TEXT_SIZE: u32 = 128;
/// Clear pixels around a text icon, so its edge does not smear.
const TEXT_EDGE: f32 = 3.0;

/// The raised frame of `icon` filling a square, and its real width for a height of 1.
fn render_text(icon: &Icon, seed: usize, opt: &usvg::Options) -> (tiny_skia::Pixmap, f32) {
    let (fw, fh) = if icon.stick { (116, 128) } else { (128, 64) };
    let svg = format!(r#"<svg xmlns="http://www.w3.org/2000/svg" width="{fw}" height="{fh}" viewBox="0 0 {fw} {fh}">{}{}</svg>"#, defs(seed), icon.frames[0]);
    let tree = usvg::Tree::from_str(&svg, opt).unwrap_or_else(|e| panic!("{}: {e}", icon.name));
    let mut pm = tiny_skia::Pixmap::new(fw * 4, fh * 4).unwrap();
    resvg::render(&tree, tiny_skia::Transform::from_scale(4.0, 4.0), &mut pm.as_mut());
    let (mut x0, mut y0, mut x1, mut y1) = (u32::MAX, u32::MAX, 0, 0);
    for (i, p) in pm.pixels().iter().enumerate() {
        if p.alpha() > 8 {
            let (x, y) = (i as u32 % (fw * 4), i as u32 / (fw * 4));
            (x0, y0, x1, y1) = (x0.min(x), y0.min(y), x1.max(x + 1), y1.max(y + 1));
        }
    }
    let (w, h) = ((x1 - x0) as f32, (y1 - y0) as f32);
    let inner = TEXT_SIZE as f32 - 2.0 * TEXT_EDGE;
    let mut out = tiny_skia::Pixmap::new(TEXT_SIZE, TEXT_SIZE).unwrap();
    out.draw_pixmap(0, 0, pm.as_ref(),
        &tiny_skia::PixmapPaint { quality: tiny_skia::FilterQuality::Bicubic, ..Default::default() },
        tiny_skia::Transform::from_row(inner / w, 0.0, 0.0, inner / h, TEXT_EDGE - x0 as f32 * inner / w, TEXT_EDGE - y0 as f32 * inner / h), None);
    (out, w / h)
}

fn main() {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("..");
    let mut opt = usvg::Options::default();
    Arc::make_mut(&mut opt.fontdb).load_font_data(include_bytes!("../font/SairaCondensed-ExtraBold.ttf").to_vec());

    let all = icons();
    let dir = root.join("src/icons");
    if dir.exists() {
        for e in fs::read_dir(&dir).unwrap() {
            let p = e.unwrap().path();
            if p.extension().is_some_and(|x| x == "png") { fs::remove_file(p).unwrap(); }
        }
    }
    fs::create_dir_all(&dir).unwrap();
    let mut rows = String::new();
    for (i, icon) in all.iter().enumerate() {
        render(icon, i, &opt).save_png(dir.join(format!("{}.png", icon.name))).unwrap();
        writeln!(rows, "  - {{ kind: add_texture, name: {0}, image: src/icons/{0}.png }}", icon.name).unwrap();
    }

    let mut only_text: Vec<Icon> = vec![button("qte_mouse_move", |_| mouse_move())];
    for (stem, label, cap) in [
        ("ps_ls", "L", Cap3::Smooth), ("ps_rs", "R", Cap3::Smooth), ("xbox_ls", "L", Cap3::Knurled), ("xbox_rs", "R", Cap3::Knurled),
        ("pad_axis3", "3", Cap3::Smooth), ("pad_axis4", "4", Cap3::Smooth),
    ] {
        // `xbox_ls` is the name of the stick's click, so the whole stick is `xbox_ls_move`.
        only_text.push(Icon { name: format!("qte_{stem}_move"), stick: true, frames: vec![stick_all(label, cap)] });
    }
    let mut widths = String::new();
    for (i, icon) in all.iter().chain(&only_text).enumerate() {
        let (stem, (pm, width)) = (&icon.name[4..], render_text(icon, i, &opt));
        pm.save_png(dir.join(format!("qti_{stem}.png"))).unwrap();
        writeln!(rows, "  - {{ kind: add_texture, name: qti_{stem}, image: src/icons/qti_{stem}.png }}").unwrap();
        writeln!(widths, "    {{ \"{stem}\", {width:.3}f }},").unwrap();
    }
    fs::write(root.join("native/src/text_icons.h"), format!(
        "/* Written by art/. Each text icon, qti_<name>, and its width for a height of 1. */\n#ifndef TEXT_ICONS_H\n#define TEXT_ICONS_H\nstatic const struct {{ const char* name; float width; }} TEXT_ICONS[] = {{\n{widths}}};\n#endif\n")).unwrap();

    let path = root.join("manifest.yaml");
    let m = fs::read_to_string(&path).expect("manifest.yaml");
    let (open, close) = ("  # icons: begin (written by art/)\n", "  # icons: end\n");
    let a = m.find(open).expect("icons begin marker") + open.len();
    let b = m.find(close).expect("icons end marker");
    fs::write(&path, format!("{}{rows}{}", &m[..a], &m[b..])).unwrap();

    let mut bits = [0u8; 34];
    for (id, _) in keys::KEYS { bits[*id as usize / 8] |= 1 << (id % 8); }
    let list = bits.iter().map(|b| format!("0x{b:02x}")).collect::<Vec<_>>().join(", ");
    fs::write(root.join("native/src/key_icons.h"), format!(
        "/* Written by art/. Bit n is set when key id n has an icon, qte_key_<n as three hex digits>. */\n#ifndef KEY_ICONS_H\n#define KEY_ICONS_H\nstatic const unsigned char KEY_ICONS[34] = {{ {list} }};\n#endif\n")).unwrap();
    println!("{} icons, {} text icons", all.len(), all.len() + only_text.len());
}
