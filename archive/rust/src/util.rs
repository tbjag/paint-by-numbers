use crate::Rgb;

pub fn get_distance(a: &Rgb, b: &Rgb) -> f32 {
    let (r, g, b) = (
        // learn tuple destructure with structs
        a.r as i32 - b.r as i32,
        a.g as i32 - b.g as i32,
        a.b as i32 - b.b as i32,
    );
    ((r * r + g * g + b * b) as f32).sqrt()
}
