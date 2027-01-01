from PIL import Image, ImageDraw, ImageFont, ImageChops
PFB = '/usr/share/texlive/texmf-dist/fonts/type1/public/amsfonts/symbols/msbm10.pfb'
SS = 16
def render(h, ox, oy, W=72, H=56):
    """the glyph N of msbm10 (blackboard-bold N), cap height about h px, box-filtered to W x H; 255 = paper"""
    size = int(h * SS * 400 / 282)
    f = ImageFont.truetype(PFB, size)
    im = Image.new('L', (W * SS, H * SS), 255); d = ImageDraw.Draw(im)
    bb = d.textbbox((0, 0), 'N', font=f)
    gw = bb[2] - bb[0]
    x = (W * SS - gw) // 2 - bb[0] + ox; y = (H * SS - (bb[3] - bb[1])) // 2 - bb[1] + oy
    d.text((x, y), 'N', font=f, fill=0)
    return im.reduce(SS), im
def crisp(img):
    return sum(min(v, 255 - v) for v in img.getdata())
def best(h):
    bestv = None
    for ox in range(0, SS, 2):
        for oy in range(0, SS, 2):
            img, _ = render(h, ox, oy)
            c = crisp(img)
            if bestv is None or c < bestv[0]: bestv = (c, ox, oy)
    return bestv
if __name__ == '__main__':
    for h in (44, 46, 48, 50, 52):
        print(h, best(h))
