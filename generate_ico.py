from PIL import Image, ImageDraw

def create_mac_icon():
    # Render at 512x512 and downsample with LANCZOS for razor-sharp anti-aliasing
    S = 512
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    # 1. Clean ocean-blue gradient background rounded tile
    bg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    bg_draw = ImageDraw.Draw(bg)
    top_col = (30, 136, 201)
    bot_col = (15, 76, 117)
    for y in range(S):
        t = y / (S - 1)
        r = int(top_col[0] + (bot_col[0] - top_col[0]) * t)
        g = int(top_col[1] + (bot_col[1] - top_col[1]) * t)
        b = int(top_col[2] + (bot_col[2] - top_col[2]) * t)
        bg_draw.line([(0, y), (S, y)], fill=(r, g, b, 255))

    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).rounded_rectangle([24, 24, S - 24, S - 24], radius=112, fill=255)
    img.paste(bg, (0, 0), mask)

    draw = ImageDraw.Draw(img)

    # 2. Bold minimalist shark-fin silhouette (cubic bezier sampled smoothly)
    def cubic(p0, p1, p2, p3, steps=40):
        pts = []
        for i in range(steps + 1):
            t = i / steps
            mt = 1 - t
            x = mt**3 * p0[0] + 3 * mt**2 * t * p1[0] + 3 * mt * t**2 * p2[0] + t**3 * p3[0]
            y = mt**3 * p0[1] + 3 * mt**2 * t * p1[1] + 3 * mt * t**2 * p2[1] + t**3 * p3[1]
            pts.append((x, y))
        return pts

    scale = S / 64.0
    p0 = (12 * scale, 43 * scale)
    p1 = (24 * scale, 43 * scale)
    p2 = (29 * scale, 18 * scale)
    p3 = (44 * scale, 15 * scale)
    p4 = (41 * scale, 27 * scale)
    p5 = (43 * scale, 37 * scale)
    p6 = (52 * scale, 43 * scale)

    fin_pts = cubic(p0, p1, p2, p3) + cubic(p3, p4, p5, p6)
    draw.polygon(fin_pts, fill=(255, 255, 255, 255))

    # 3. Crisp sky-blue bottom data baseline
    draw.rounded_rectangle(
        [int(12 * scale), int(48 * scale), int(52 * scale), int(52.5 * scale)],
        radius=int(2.25 * scale),
        fill=(125, 211, 252, 255),
    )

    icon_256 = img.resize((256, 256), Image.LANCZOS)
    icon_sizes = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
    icon_256.save("resources/app.ico", format="ICO", sizes=icon_sizes)
    print("app.ico generated successfully!")

if __name__ == "__main__":
    create_mac_icon()
