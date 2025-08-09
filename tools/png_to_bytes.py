import sys
from PIL import Image
import os

def png_to_bytes(png_path):
    # Load the image
    image = Image.open(png_path).convert("RGBA")  # Ensure RGBA format

    # Get raw pixel data as a flat list of bytes
    pixel_data = list(image.tobytes())  # Already in RGBA order

    # Determine output path
    base_name = os.path.splitext(os.path.basename(png_path))[0]
    output_path = base_name + ".bytes"

    # Write to .bytes file
    with open(output_path, "wb") as f:
        width, height = image.size
        f.write(width.to_bytes(8, byteorder="little"))
        f.write(height.to_bytes(8, byteorder="little"))
        f.write(bytearray(pixel_data))

    print(f"Exported {len(pixel_data)} bytes to {output_path}")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python png_to_bytes.py <image.png>")
        sys.exit(1)

    png_to_bytes(sys.argv[1])
