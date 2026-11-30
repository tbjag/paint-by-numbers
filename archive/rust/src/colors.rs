use crate::{Rgb, util::get_distance};
use std::collections::HashMap;

#[derive(Clone, Debug, PartialEq, Hash, Eq)]
pub struct Grid {
    width: usize,
    height: usize,
    pixels: Vec<u8>,
}

impl Grid {
    pub fn new(
        chopped_img: &[Rgb],
        lookup: &HashMap<Rgb, usize>,
        width: usize,
        height: usize,
    ) -> Self {
        let mut pixels: Vec<u8> = vec![];

        for p in chopped_img {
            // k should always be small so u8 is fine here
            let value = *lookup.get(p).unwrap() as u8;
            pixels.push(value);
        }
        Grid {
            width,
            height,
            pixels,
        }
    }

    pub fn get(&self, x: usize, y: usize) -> u8 {
        self.pixels[y * self.width + x]
    }

    pub fn set(&mut self, x: usize, y: usize, value: u8) {
        self.pixels[y * self.width + x] = value;
    }
}

fn build_color_distance_matrix(color_palette: &[Rgb]) -> Vec<Vec<f32>> {
    let size = color_palette.len();
    let mut color_distance: Vec<Vec<f32>> = vec![vec![0.0; size]; size];

    for (j, c2) in color_palette.iter().enumerate() {
        for (i, c1) in color_palette.iter().enumerate() {
            let d = get_distance(c1, c2);
            color_distance[i][j] = d;
            color_distance[j][i] = d;
        }
    }
    color_distance
}

// write tests here
// claude --resume e59850c9-0c78-439c-93e9-336f5b14e0df