"""Renderiza as cenas capturadas pelo teste C com as ROMs finais do Quartus.
Reutiliza o renderizador de previas do projeto; nao simula o sinal VGA nem o tremor do fundo.
Uso na raiz: python3 tests/visualizacao/renderizar_evidencias.py /tmp/hfscenes docs/evidencias
"""
from pathlib import Path
import sys, json, re
from PIL import Image
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from renderizar import ler_mif, rgb, renderizar
raiz=Path(__file__).resolve().parents[2]
sprites=ler_mif(raiz/'fpga/Memoria/sprites105.mif')
tiles=ler_mif(raiz/'fpga/Memoria/tiles_655_8x8.mif')
fundos=[]
for n in range(3):
    texto=(raiz/f'fpga/tilemap_{n}.hex').read_text()
    mapa=[int(t,16) for t in re.sub(r'//[^\n]*','',texto).split()]
    assert len(mapa)==1200
    im=Image.new('RGB',(320,240))
    im.putdata([rgb(tiles[mapa[y//8*40+x//8]*64+y%8*8+x%8]) for y in range(240) for x in range(320)])
    fundos.append(im)
origem,destino=map(Path,sys.argv[1:3]); destino.mkdir(parents=True,exist_ok=True)
# A paleta RGB332 tem 256 cores; usa-la diretamente evita quantizacao adicional.
paleta=Image.new('P',(1,1)); paleta.putpalette([v for c in range(256) for v in rgb(c)])
for nome in ('ataque','defesa','salto','pausa','vitoria','perfect','partida_completa'):
    quadros=[]
    for p in sorted(origem.glob(f'{nome}_*.json')):
        im=renderizar(json.loads(p.read_text()),sprites,fundos).resize((640,480),Image.Resampling.NEAREST)
        quadros.append(im.quantize(palette=paleta,dither=Image.Dither.NONE))
    assert quadros, nome
    quadros[0].save(destino/f'sim_{nome}.gif',save_all=True,append_images=quadros[1:],duration=100,loop=0,optimize=True,disposal=1)
    print(nome,len(quadros),'quadros')
