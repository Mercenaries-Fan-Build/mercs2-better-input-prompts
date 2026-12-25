//! The drawings, as SVG. A button frame is 64 units tall in a 128-wide cell, `p` false raised and
//! true pressed. A stick frame is 116x128, `f` 0 to 2 as it tilts.
use crate::keys::Cap;

const INK: &str = "#17150f";
const BONE: &str = "#efe8d4";
const HOT: &str = "#e2b33c";

/// Scuffs over whatever is drawn in the group that uses filter `w`.
pub fn defs(seed: usize) -> String {
    format!(
        r#"<defs><filter id="w" x="-5%" y="-5%" width="110%" height="110%" color-interpolation-filters="sRGB"><feTurbulence type="fractalNoise" baseFrequency=".16 .3" numOctaves="3" seed="{}"/><feColorMatrix type="matrix" values="0 0 0 0 .1  0 0 0 0 .08  0 0 0 0 .05  0 0 0 -5.5 1.95"/><feComposite in2="SourceGraphic" operator="in"/><feMerge><feMergeNode in="SourceGraphic"/><feMergeNode/></feMerge></filter></defs>"#,
        seed % 7 + 2
    )
}

fn esc(s: &str) -> String {
    s.replace('&', "&amp;").replace('<', "&lt;")
}

/// Centred text. `max` squeezes it into that width when its natural width would be more.
fn text(s: &str, x: f32, y: f32, size: f32, fill: &str, max: Option<f32>) -> String {
    let natural = s.chars().count() as f32 * size * 0.56;
    let k = max.map_or(1.0, |m| (m / natural).min(1.0));
    format!(
        r#"<g transform="translate({x} {y}) scale({k} 1)"><text font-family="Saira Condensed" font-weight="800" font-size="{size}" text-anchor="middle" fill="{fill}">{}</text></g>"#,
        esc(s)
    )
}

fn arrow(cx: f32, cy: f32, deg: i32, s: f32, fill: &str, stroke: f32) -> String {
    format!(
        r#"<path transform="translate({cx} {cy}) rotate({deg}) scale({s})" d="M-14 -6H0V-14L16 0L0 14V6H-14Z" fill="{fill}" stroke="{INK}" stroke-width="{stroke}" stroke-linejoin="round"/>"#
    )
}

fn cap_body(cx: f32, w: f32, p: bool) -> (String, f32) {
    let (drop, wall) = if p { (7.0, 2.0) } else { (0.0, 9.0) };
    let (x, y, h) = (cx - w / 2.0, 8.0 + drop, 40.0);
    let face = if p { HOT } else { BONE };
    (
        format!(
            r##"<rect x="{}" y="{}" width="{}" height="{}" rx="11" fill="{INK}"/><rect x="{}" y="{}" width="{}" height="{}" rx="9" fill="#8d846c"/><g filter="url(#w)"><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{face}"/></g><rect x="{}" y="{}" width="{}" height="{}" rx="6" fill="#fff" opacity=".35"/>"##,
            x - 3.0, y - 3.0, w + 6.0, h + wall + 6.0,
            x - 1.0, y + 4.0, w + 2.0, h + wall - 3.0,
            x + 4.0, y + 2.5, w - 8.0, h - 9.0
        ),
        y,
    )
}

fn mouse(cx: f32, label: &str, left: bool, right: bool, wheel: bool, side: bool, arrows: (bool, bool), p: bool) -> String {
    let lit = |on: bool| if on { if p { HOT } else { "#cdbf96" } } else { BONE };
    let mut s = format!(r##"<g transform="translate({} 0)">"##, cx - 32.0);
    if side {
        s += &format!(r##"<rect x="{}" y="24" width="9" height="17" rx="3" fill="{}" stroke="{INK}" stroke-width="3"/>"##, if p { 7.5 } else { 5.0 }, lit(true));
    }
    s += &format!(
        r##"<path d="M32 3C17 3 10 12 10 25V41C10 54 19 62 32 62S54 54 54 41V25C54 12 47 3 32 3Z" fill="{INK}"/><g filter="url(#w)"><path d="M14 32H50V41C50 52 42 58 32 58S14 52 14 41Z" fill="{BONE}"/><path d="M31 7C19 7 14 14 14 24V29H31Z" fill="{}"/><path d="M33 7C45 7 50 14 50 24V29H33Z" fill="{}"/></g><rect x="27.5" y="10" width="9" height="16" rx="4.5" fill="{}" stroke="{INK}" stroke-width="3"/>"##,
        lit(left), lit(right), if wheel { lit(true) } else { "#8d846c" }
    );
    s += &text(label, 32.0, 52.0, 20.0, INK, Some(30.0));
    s += "</g>";
    let d = if p { 3.0 } else { 0.0 };
    if arrows.0 {
        s += &arrow(cx + 38.0, 18.0 - d, -90, 0.62, if p { HOT } else { BONE }, 5.0);
    }
    if arrows.1 {
        s += &arrow(cx + 38.0, 46.0 + d, 90, 0.62, if p { HOT } else { BONE }, 5.0);
    }
    s
}

pub fn key(cap: &Cap, p: bool) -> String {
    match cap {
        Cap::Text(l) if l.chars().count() == 1 => {
            let (b, y) = cap_body(64.0, 42.0, p);
            b + &text(l, 64.0, y + 31.0, 33.0, INK, None)
        }
        Cap::Text(l) => {
            let w = (24.0 + l.chars().count() as f32 * 12.0).min(94.0);
            let (b, y) = cap_body(64.0, w, p);
            b + &text(l, 64.0, y + 27.0, 21.0, INK, Some(w - 14.0))
        }
        Cap::Arrow(d) => {
            let (b, y) = cap_body(64.0, 42.0, p);
            b + &arrow(64.0, y + 20.0, *d, 0.85, INK, 0.0)
        }
        Cap::Mouse(n) => {
            let label = match n { 1 => "L".into(), 2 => "R".into(), 3 => "M".into(), n => format!("{n}") };
            mouse(64.0, &label, *n == 1, *n == 2, *n == 3, *n > 3, (false, false), p)
        }
        Cap::Wheel(u, d) => mouse(64.0, "", false, false, true, false, (*u, *d), p),
    }
}

/// An action with nothing bound to it on this device: an empty, dashed cap.
pub fn unbound(p: bool) -> String {
    let y = if p { 15.0 } else { 11.0 };
    format!(r##"<rect x="42" y="{y}" width="44" height="42" rx="9" fill="{INK}" fill-opacity=".75" stroke="{BONE}" stroke-width="3.5" stroke-dasharray="7 5"/>"##)
        + &text("?", 64.0, y + 32.0, 33.0, BONE, None)
}

fn disc(face: &str, side: &str, inner: &str, p: bool) -> String {
    let (y, wall) = if p { (33.0, 3.0) } else { (26.0, 11.0) };
    let (a, b) = (y + wall, y + wall - 1.0);
    format!(
        r##"<g transform="translate(32 0)"><path d="M3 {y}V{a}A29 26 0 0 0 61 {a}V{y}A29 26 0 0 0 3 {y}Z" fill="{INK}"/><path d="M6 {y}V{b}A26 23 0 0 0 58 {b}V{y}Z" fill="{side}"/><g filter="url(#w)"><ellipse cx="32" cy="{y}" rx="26" ry="23" fill="{face}"/></g><path d="M10 {0}A23 19 0 0 1 54 {0}A24 15 0 0 0 10 {0}Z" fill="#fff" opacity=".3"/><g transform="translate(32 {y})">{inner}</g></g>"##,
        y - 6.0
    )
}

pub fn letter(l: &str, face: &str, side: &str, p: bool) -> String {
    let t = |extra: &str, fill: &str| format!(r#"<text font-family="Saira Condensed" font-weight="800" font-size="37" text-anchor="middle" y="13" fill="{fill}" {extra}>{l}</text>"#);
    let inner = t(&format!(r#"stroke="{INK}" stroke-width="6" stroke-linejoin="round""#), INK) + &t("", "#fff");
    disc(face, side, &inner, p)
}

pub fn shape(d: &str, colour: &str, p: bool) -> String {
    disc("#3a3c44", "#1f2026", &format!(r#"<path d="{d}" fill="none" stroke="{colour}" stroke-width="5.4" stroke-linejoin="round" stroke-linecap="round"/>"#), p)
}

/// A plain numbered button, for a pad whose button positions the game does not know.
pub fn numbered(n: u32, p: bool) -> String {
    disc("#5b5e52", "#34362d", &text(&n.to_string(), 0.0, 11.0, 30.0, BONE, Some(34.0)), p)
}

/// Shoulder, trigger and small menu buttons: a dark pad-coloured bar with its name on it.
pub fn bar(l: &str, trigger: bool, p: bool) -> String {
    let (y, wall) = if p { (17.0, 2.0) } else { (10.0, 9.0) };
    let w: f32 = if l.len() <= 2 { 56.0 } else { (28.0 + l.len() as f32 * 10.0).min(94.0) };
    let (x, h) = (64.0 - w / 2.0, 36.0);
    let r = if trigger { 17.0 } else { 9.0 };
    let face = if p { HOT } else { "#3a3c44" };
    let round = |x: f32, y: f32, w: f32, h: f32, r: f32| {
        // The top corners take `r`; the bottom ones stay tight.
        format!("M{x} {}V{}Q{x} {} {} {}H{}Q{} {} {} {}V{}Q{} {} {} {}H{}Q{x} {} {x} {}Z",
            y + h - 8.0, y + r, y, x + r, y, x + w - r, x + w, y, x + w, y + r, y + h - 8.0,
            x + w, y + h, x + w - 8.0, y + h, x + 8.0, y + h, y + h - 8.0)
    };
    format!(
        r##"<path d="{}" fill="{INK}"/><path d="{}" fill="#1f2026"/><g filter="url(#w)"><path d="{}" fill="{face}"/></g>"##,
        round(x - 3.0, y - 3.0, w + 6.0, h + wall + 6.0, r + 3.0),
        round(x, y + 6.0, w, h + wall - 6.0, 9.0),
        round(x, y, w, h, r)
    ) + &text(l, 64.0, y + if l.len() <= 2 { 28.0 } else { 26.0 }, if l.len() <= 2 { 29.0 } else { 21.0 }, if p { INK } else { BONE }, Some(w - 14.0))
}

/// D-pad with one arm lit. 0 left, 1 right, 2 down, 3 up: the game's own order.
pub fn dpad(dir: usize, p: bool) -> String {
    let y = if p { 34.0 } else { 31.0 };
    let deg = [180, 0, 90, -90][dir];
    let cross = |g: f32| {
        let (a, b) = (27.0 + g, 10.0 + g);
        format!("M{} {}H{}V{}H{}V{}H{}V{}H{}V{}H{}V{}H{}Z", 64.0 - b, y - a, 64.0 + b, y - b, 64.0 + a, y + b, 64.0 + b, y + a, 64.0 - b, y + b, 64.0 - a, y - b, 64.0 - b)
    };
    format!(
        r##"<path d="{}" fill="{INK}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/><g filter="url(#w)"><path d="{}" fill="#4b4d55"/></g><g transform="translate(64 {y}) rotate({deg})"><path d="M10 -9H25V9H10Z" fill="{}"/><path d="M14 -6L22 0L14 6Z" fill="{INK}"/></g>"##,
        cross(1.0), cross(-1.0), if p { HOT } else { BONE }
    )
}

/// Which stick, and how its cap looks.
#[derive(Clone, Copy)]
pub enum Cap3 { Smooth, Knurled }

/// A stick leaning `dir` (the game's order, as [`dpad`]) with `label` on its cap.
pub fn stick(label: &str, cap: Cap3, dir: usize, f: usize) -> String {
    let (dx, dy, deg) = [(-1.0, 0.0, 180), (1.0, 0.0, 0), (0.0, 1.0, 90), (0.0, -1.0, -90)][dir];
    let (cx, cy) = (58.0f32, 64.0f32);
    let o = f as f32 * 7.0;
    let (sx, sy) = (cx + dx * o, cy + dy * o);
    let a = 34.0 + f as f32 * 4.0;
    let top = match cap {
        Cap3::Smooth => format!(r##"<circle cx="{sx}" cy="{sy}" r="13.5" fill="#2a2b31"/><path d="M{} {}A13 13 0 0 1 {} {}" stroke="#75777f" stroke-width="2" fill="none"/>"##, sx - 11.0, sy - 6.0, sx + 11.0, sy - 6.0),
        Cap3::Knurled => format!(r##"<circle cx="{sx}" cy="{sy}" r="17" fill="none" stroke="#85878d" stroke-width="3" stroke-dasharray="2 2.4"/><circle cx="{sx}" cy="{sy}" r="12.5" fill="#33343a"/>"##),
    };
    format!(r##"<circle cx="{cx}" cy="{cy}" r="31" fill="{BONE}" stroke="{INK}" stroke-width="3"/><circle cx="{cx}" cy="{cy}" r="26" fill="{INK}"/>"##)
        + &arrow(cx + dx * a, cy + dy * a, deg, 0.8, BONE, 4.4)
        + &format!(r##"<g filter="url(#w)"><circle cx="{sx}" cy="{sy}" r="21" fill="#4b4d55" stroke="{INK}" stroke-width="3"/></g>{top}"##)
        + &text(label, sx, sy + 7.0, 20.0, BONE, Some(20.0))
}

/// A whole stick, for "move" and "aim": a large cap with an arrow each way.
pub fn stick_all(label: &str, cap: Cap3) -> String {
    let (cx, cy) = (58.0f32, 64.0f32);
    let rim = match cap { Cap3::Smooth => "", Cap3::Knurled => r##" stroke-dasharray="3 3""## };
    [(-1.0f32, 0.0f32, 180), (1.0, 0.0, 0), (0.0, 1.0, 90), (0.0, -1.0, -90)]
        .map(|(x, y, deg)| arrow(cx + x * 37.0, cy + y * 37.0, deg, 0.9, BONE, 4.4)).concat()
        + &format!(r##"<g filter="url(#w)"><circle cx="{cx}" cy="{cy}" r="34" fill="#4b4d55" stroke="{INK}" stroke-width="4"/></g><circle cx="{cx}" cy="{cy}" r="27" fill="#2a2b31" stroke="#85878d" stroke-width="3"{rim}/>"##)
        + &text(label, cx, cy + 14.0, 42.0, BONE, None)
}

/// Moving the mouse: the mouse with an arrow each side.
pub fn mouse_move() -> String {
    arrow(28.0, 32.0, 180, 0.8, BONE, 4.4) + &arrow(100.0, 32.0, 0, 0.8, BONE, 4.4)
        + &mouse(64.0, "", false, false, false, false, (false, false), false)
}
