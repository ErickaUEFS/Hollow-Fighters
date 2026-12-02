#!/usr/bin/env python3
"""Previa por comandos: le as mesmas imagens e atributos enviados a GPU.

Nao e um backend do jogo. A DE1-SoC continua usando somente o Assembly.
Dependencia opcional do computador: Pillow.
"""
from pathlib import Path
import json
import re
import sys
from PIL import Image, ImageDraw


def ler_mif(caminho):
    texto = caminho.read_text()
    tamanho = int(re.search(r"DEPTH\s*=\s*(\d+)", texto, re.I)[1])
    conteudo = bytearray(tamanho)
    radix = re.search(r"ADDRESS_RADIX\s*=\s*(\w+)", texto, re.I)[1]
    base = 16 if radix.upper() == "HEX" else 10
    for a, b, valor in re.findall(r"\[\s*([\dA-Fa-f]+)\s*\.\.\s*([\dA-Fa-f]+)\s*\]\s*:\s*([\dA-Fa-f]+)\s*;", texto):
        inicio, fim, cor = int(a, base), int(b, base), int(valor, 16)
        conteudo[inicio:fim + 1] = bytes([cor]) * (fim - inicio + 1)
    for a, valor in re.findall(r"^\s*([\dA-Fa-f]+)\s*:\s*([\dA-Fa-f]+)\s*;", texto, re.M):
        conteudo[int(a, base)] = int(valor, 16)
    return bytes(conteudo)


def rgb(cor):
    # O driver VGA enviado pela equipe usa preenchimento com zeros nos bits baixos.
    return ((cor >> 5) * 32, ((cor >> 2) & 7) * 32, (cor & 3) * 64)


def carregar_recursos(raiz):
    sprites = (raiz / "assets/sprites_rrrgggbb.bin").read_bytes()
    tiles = ler_mif(raiz / "assets/tiles_400_8x8.mif")
    backgrounds = []
    for n in range(4):
        texto = (raiz / f"assets/tilemap_{n}.hex").read_text()
        mapa = [int(t, 16) for t in re.sub(r"//[^\n]*", "", texto).split()]
        assert len(mapa) == 1200
        dados = bytes(tiles[mapa[y // 8 * 40 + x // 8] * 64 + (y % 8) * 8 + x % 8]
                      for y in range(240) for x in range(320))
        im = Image.new("RGB", (320, 240))
        im.putdata([rgb(c) for c in dados])
        backgrounds.append(im)
    return sprites, backgrounds


def renderizar(cena, sprites, backgrounds):
    im = backgrounds[cena["background"]].copy()
    desenho = ImageDraw.Draw(im)
    for x, y, largura, altura, cor, tipo, vis in cena["poligonos"]:
        if vis:
            if not cor:
                continue
            cor = cena["paleta"][cor]
            if tipo:
                desenho.polygon([(x, y), (x + largura, y), (x + largura // 2, y + altura)], fill=rgb(cor))
            else:
                # O rasterizador original inclui ambas as bordas do retangulo.
                desenho.rectangle((x, y, x + largura, y + altura), fill=rgb(cor))
    for x, y, imagem, codigo, vis, h, v in cena["sprites"]:
        if not vis:
            continue
        escala = {0: 4, 1: 1, 2: 2, 3: 4}[codigo]
        dados = sprites[imagem * 256:(imagem + 1) * 256]
        sprite = Image.new("RGBA", (16, 16))
        sprite.putdata([(*rgb(c), 255 if c else 0) for c in dados])
        if h:
            sprite = sprite.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if v:
            sprite = sprite.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        sprite = sprite.resize((16 * escala, 16 * escala), Image.Resampling.NEAREST)
        im.paste(sprite, (x * escala, y * escala), sprite)
    return im


def main():
    raiz = Path(sys.argv[1] if len(sys.argv) > 1 else "..").resolve()
    sprites, backgrounds = carregar_recursos(raiz)
    assert ler_mif(raiz / "assets/sprites_rrrgggbb.mif") == sprites
    previa = raiz / "previas"
    quadros = []
    for p in sorted((previa / "dados").glob("*.json")):
        im = renderizar(json.loads(p.read_text()), sprites, backgrounds)
        if p.stem.startswith("intro_"):
            quadros.append(im.resize((640, 480), Image.Resampling.NEAREST))
        else:
            im.resize((640, 480), Image.Resampling.NEAREST).save(previa / f"{p.stem}.png")
    if quadros:
        quadros[0].save(previa / "introducao.gif", save_all=True, append_images=quadros[1:],
                        duration=100, loop=0, optimize=False)
    nomes = ["01_menu", "02_opcoes", "03_personagens", "04_p1_confirmado", "05_arenas", "06_partida_pronta"]
    rotulos = ["MENU INICIAL", "OPCOES", "SELECAO DE PERSONAGENS", "P1 CONFIRMADO - AGUARDA P2", "SELECAO DE ARENA - P1", "PARTIDA PREPARADA - SEM LUTA"]
    contato = Image.new("RGB", (1280, 1560), "#101828")
    desenho = ImageDraw.Draw(contato)
    for n, (nome, rotulo) in enumerate(zip(nomes, rotulos)):
        x, y = (n % 2) * 640, (n // 2) * 520
        desenho.text((x + 16, y + 12), rotulo, fill="#eeeeee")
        contato.paste(Image.open(previa / f"{nome}.png"), (x, y + 40))
    contato.save(previa / "telas.png")
    print("Previas geradas a partir das chamadas reais da camada grafica.")


if __name__ == "__main__":
    main()
