import os
import sys
from PIL import Image, ImageEnhance

SUPPORTED_EXTENSIONS = (".jpg", ".jpeg", ".png", ".bmp", ".webp")


def get_average_color(image: Image.Image) -> tuple[int, int, int]:
	"""
	Calculates the average (R, G, B) color of an RGB image by resizing it to 1x1.
	input: image - PIL Image in RGB mode
	output: (R, G, B) tuple representing the average color
	"""
	small = image.resize((1, 1), Image.Resampling.BILINEAR)
	return small.getpixel((0, 0))


def color_distance(c1: tuple[int, int, int], c2: tuple[int, int, int]) -> int:
	"""
	Calculates squared Euclidean distance between two RGB colors (no sqrt needed for comparison).
	input: c1, c2 - (R, G, B) color tuples
	output: integer squared distance
	"""
	return (c1[0] - c2[0]) ** 2 + (c1[1] - c2[1]) ** 2 + (c1[2] - c2[2]) ** 2


def load_tiles(tiles_dir: str, tile_size: int) -> list[tuple[tuple[int, int, int], Image.Image]]:
	"""
	Loads all supported images from tiles_dir, resizes them to tile_size x tile_size,
	and stores each tile alongside its average RGB color.
	input: tiles_dir - path to folder containing tile images, tile_size - pixel size of each square tile
	output: list of (average_rgb, resized_image) pairs
	"""
	tiles = []
	if not os.path.isdir(tiles_dir):
		return tiles

	for filename in os.listdir(tiles_dir):
		if not filename.lower().endswith(SUPPORTED_EXTENSIONS):
			continue
		full_path = os.path.join(tiles_dir, filename)
		if not os.path.isfile(full_path):
			continue
		try:
			with Image.open(full_path) as img:
				tile = img.convert("RGB").resize((tile_size, tile_size), Image.Resampling.LANCZOS)
				tiles.append((get_average_color(tile), tile))
		except OSError:
			continue

	return tiles


def build_mosaic(
	input_path: str,
	tiles_dir: str,
	output_path: str,
	tile_size: int = 24,
	grid_cols: int = 40,
) -> None:
	"""
	Generates a photo-mosaic image from input_path using images from tiles_dir
	and saves the result to output_path.
	input: input_path - source image path, tiles_dir - tiles folder path, output_path - destination file path,
	       tile_size - size of each tile in pixels, grid_cols - number of mosaic columns
	output: none
	"""
	with Image.open(input_path) as src:
		src_rgb = src.convert("RGB")

	width, height = src_rgb.size
	grid_cols = max(1, min(grid_cols, width))
	grid_rows = max(1, round(grid_cols * (height / width)))

	# Downscale source so each pixel represents one tile cell
	sampled = src_rgb.resize((grid_cols, grid_rows), Image.Resampling.BILINEAR)

	tiles = load_tiles(tiles_dir, tile_size)
	if not tiles:
		# Fallback: use the source image itself as a base tile if no external tiles exist
		base_tile = src_rgb.resize((tile_size, tile_size), Image.Resampling.LANCZOS)
		tiles = [(get_average_color(base_tile), base_tile)]

	mosaic_img = Image.new("RGB", (grid_cols * tile_size, grid_rows * tile_size))

	for y in range(grid_rows):
		for x in range(grid_cols):
			target_color = sampled.getpixel((x, y))
			best_color, best_tile = min(tiles, key=lambda t: color_distance(target_color, t[0]))

			# Gently blend tile toward target cell color for cleaner visual accuracy
			tinted = Image.blend(best_tile, Image.new("RGB", (tile_size, tile_size), target_color), 0.35)
			mosaic_img.paste(tinted, (x * tile_size, y * tile_size))

	mosaic_img.save(output_path)


def main() -> int:
	"""
	Parses CLI arguments and runs the mosaic generator.
	input: none (reads sys.argv)
	output: exit code (0 on success, 1 on error)
	"""
	if len(sys.argv) < 4:
		print("Usage: python mosaic.py <input_image> <tiles_dir> <output_image> [tile_size] [grid_cols]")
		return 1

	input_path = sys.argv[1]
	tiles_dir = sys.argv[2]
	output_path = sys.argv[3]
	tile_size = int(sys.argv[4]) if len(sys.argv) > 4 else 24
	grid_cols = int(sys.argv[5]) if len(sys.argv) > 5 else 40

	if not os.path.isfile(input_path):
		print(f"Error: Input image not found: {input_path}")
		return 1

	build_mosaic(input_path, tiles_dir, output_path, tile_size, grid_cols)
	print(f"Mosaic created successfully: {output_path}")
	return 0


if __name__ == "__main__":
	sys.exit(main())
