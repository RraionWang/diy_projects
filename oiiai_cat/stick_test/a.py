from PIL import Image
import os

def rgb_to_rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

def convert_image_to_rgb565_array(image_path):
    image = Image.open(image_path).convert("RGBA")  # 确保支持透明
    width, height = image.size
    rgb565_array = []

    for y in range(height):
        for x in range(width):
            pixel = image.getpixel((x, y))
            if len(pixel) == 4:
                r, g, b, a = pixel
                # 可选：如果透明，设为黑色（或跳过）
                if a < 128:  # 透明像素设为黑色
                    r = g = b = 0
            else:
                r, g, b = pixel[:3]
            rgb565 = rgb_to_rgb565(r, g, b)
            rgb565_array.append(rgb565)

    return rgb565_array, width, height

# === 配置 ===
input_dir = r'C:/Users/15768/Downloads/ezgif-split'
output_file = r'C:/Users/15768/Downloads/animation_frames.h'

# 获取所有 PNG 文件并排序（确保顺序正确！）
png_files = [f for f in os.listdir(input_dir) if f.endswith('.png')]
png_files.sort(key=lambda x: int(''.join(filter(str.isdigit, x))) if any(c.isdigit() for c in x) else x)

print(f"找到 {len(png_files)} 个 PNG 文件，正在转换...")

with open(output_file, 'w') as f_out:
    f_out.write("// 自动生成的动画帧数组 - RGB565\n")
    f_out.write("#ifndef ANIMATION_FRAMES_H\n")
    f_out.write("#define ANIMATION_FRAMES_H\n\n")

    frame_arrays = []
    widths = set()
    heights = set()

    for filename in png_files:
        array, w, h = convert_image_to_rgb565_array(os.path.join(input_dir, filename))
        widths.add(w)
        heights.add(h)
        var_name = os.path.splitext(filename)[0].replace('-', '_').replace(' ', '_')
        f_out.write(f"const uint16_t {var_name}[] = {{\n")
        # 每行放 16 个值，便于阅读
        for i, val in enumerate(array):
            if i % 16 == 0:
                f_out.write("  ")
            f_out.write(f"0x{val:04X}, ")
            if i % 16 == 15:
                f_out.write("\n")
        if len(array) % 16 != 0:
            f_out.write("\n")
        f_out.write("};\n\n")
        frame_arrays.append(var_name)

    # 生成帧指针数组（方便在 Arduino 中循环播放）
    if frame_arrays:
        f_out.write("// 帧数组索引\n")
        f_out.write(f"const uint16_t* ANIMATION_FRAMES[] = {{\n")
        for name in frame_arrays:
            f_out.write(f"  {name},\n")
        f_out.write("};\n\n")

        f_out.write(f"#define FRAME_COUNT {len(frame_arrays)}\n")
        f_out.write(f"#define FRAME_WIDTH  {list(widths)[0]}\n")
        f_out.write(f"#define FRAME_HEIGHT {list(heights)[0]}\n")

    f_out.write("\n#endif // ANIMATION_FRAMES_H\n")

print(f"✅ 已成功生成文件：{output_file}")