#!/usr/bin/env python3
"""Gera PNGs ilustrativos (não são fotos reais) para docs/prints/:
  - oled_remoto.png / oled_manual.png: layout da OLED 128x64 igual a desenhar() do .ino
  - pagina_web.png: maquete da página servida em GET / (pagina.h)
Uso: python tools/gerar_prints.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(__file__), "..", "docs", "prints")
FONT_PIX = ImageFont.load_default()


def fonte(tam, negrito=False):
    nomes = ["arialbd.ttf", "DejaVuSans-Bold.ttf"] if negrito else ["arial.ttf", "DejaVuSans.ttf"]
    for n in nomes + ["C:/Windows/Fonts/" + nomes[0]]:
        try:
            return ImageFont.truetype(n, tam)
        except OSError:
            pass
    return ImageFont.load_default()


def oled(nome, ip, modo, pct):
    tela = Image.new("1", (128, 64), 0)
    d = ImageDraw.Draw(tela)
    d.text((0, -1), ip, fill=1, font=FONT_PIX)
    d.text((0, 11), "Modo: " + modo, fill=1, font=FONT_PIX)
    # texto tamanho 3 (fonte 6x8 ampliada 3x, como setTextSize(3))
    big = Image.new("1", (40, 10), 0)
    ImageDraw.Draw(big).text((0, -1), f"{pct:3d}%", fill=1, font=FONT_PIX)
    big = big.resize((120, 30), Image.NEAREST)
    tela.paste(big, (0, 24))
    d.rectangle([0, 54, 127, 63], outline=1)
    d.rectangle([2, 56, 2 + (124 * pct) // 100 - 1, 61], fill=1)
    esc = 5
    img = tela.convert("RGB").resize((128 * esc, 64 * esc), Image.NEAREST)
    px = img.load()
    for y in range(img.height):          # tom azulado típico do SSD1306
        for x in range(img.width):
            if px[x, y] != (0, 0, 0):
                px[x, y] = (150, 220, 255)
    moldura = Image.new("RGB", (img.width + 40, img.height + 40), (25, 25, 30))
    moldura.paste(img, (20, 20))
    moldura.save(os.path.join(OUT, nome))


def pagina(nome, duty=75, modo="remoto", pot=41, pwm=543):
    W, H = 760, 980
    img = Image.new("RGB", (W, H), (15, 23, 42))
    d = ImageDraw.Draw(img)
    cx, top, cw, ch = W // 2, 70, 600, 820
    d.rounded_rectangle([cx - cw // 2, top, cx + cw // 2, top + ch], 32, fill=(30, 41, 59))
    d.text((cx, top + 70), "Painel de LED", fill=(226, 232, 240), font=fonte(40, True), anchor="mm")
    d.text((cx, top + 120), "ESP32 · PWM com correção gama", fill=(148, 163, 184), font=fonte(24), anchor="mm")
    b = duty / 100
    r = 96
    lx, ly = cx, top + 280
    for k in range(int(60 * b), 0, -4):    # brilho em volta da "lâmpada"
        a = int(40 * (1 - k / 61))
        d.ellipse([lx - r - k, ly - r - k, lx + r + k, ly + r + k], fill=(30 + a, 41 + a, 59 - a // 3))
    cor = tuple(int(30 + (c - 30) * (0.12 + 0.88 * b)) for c in (250, 204, 21))
    d.ellipse([lx - r, ly - r, lx + r, ly + r], fill=cor)
    d.text((cx, top + 470), f"{duty}%", fill=(226, 232, 240), font=fonte(80, True), anchor="mm")
    sx1, sx2, sy = cx - 250, cx + 250, top + 570
    d.rounded_rectangle([sx1, sy - 6, sx2, sy + 6], 6, fill=(71, 85, 105))
    kx = sx1 + int((sx2 - sx1) * b)
    d.rounded_rectangle([sx1, sy - 6, kx, sy + 6], 6, fill=(250, 204, 21))
    d.ellipse([kx - 18, sy - 18, kx + 18, sy + 18], fill=(250, 204, 21))
    txt = "remoto (web)" if modo == "remoto" else "manual (potenciômetro)"
    fg, bg = ((56, 189, 248), (12, 74, 110)) if modo == "remoto" else ((249, 115, 22), (124, 45, 18))
    f = fonte(26, True)
    w = d.textlength(txt, font=f) + 48
    d.rounded_rectangle([cx - w / 2, top + 640, cx + w / 2, top + 690], 25, fill=bg)
    d.text((cx, top + 665), txt, fill=fg, font=f, anchor="mm")
    d.text((cx, top + 750), f"pot: {pot}% · PWM: {pwm}/1023", fill=(148, 163, 184), font=fonte(24), anchor="mm")
    d.text((cx, H - 40), "maquete ilustrativa da página servida pelo ESP32", fill=(100, 116, 139), font=fonte(20), anchor="mm")
    img.save(os.path.join(OUT, nome))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    oled("oled_remoto.png", "192.168.0.42", "WEB", 75)
    oled("oled_manual.png", "192.168.0.42", "POT", 30)
    pagina("pagina_web.png")
    print("ok")
