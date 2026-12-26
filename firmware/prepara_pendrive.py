#!/usr/bin/env python3
import argparse
import json
import os
from pathlib import Path

parser = argparse.ArgumentParser(description='Prepara /cyberdeck no pendrive sem formatar nem tocar outros arquivos')
parser.add_argument('pendrive', help='raiz montada do pendrive')
parser.add_argument('--mover', action='store_true', help='remove os HTMLs-fonte do repositório após conferir a cópia')
args = parser.parse_args()
repo = Path(__file__).resolve().parent.parent
previa = repo / 'previa'
raiz = Path(args.pendrive).expanduser().resolve()
if not raiz.is_dir() or raiz == Path('/'):
    parser.error('informe a raiz montada e válida do pendrive')
base = raiz / 'cyberdeck'
for pasta in (base, base / 'templates', base / 'credenciais'):
    if pasta.is_symlink():
        parser.error(f'atalhos não são aceitos: {pasta}')
    pasta.mkdir(exist_ok=True)
    if not pasta.is_dir() or not pasta.resolve().is_relative_to(raiz):
        parser.error(f'destino fora do pendrive: {pasta}')

def origem_destino(id, grupo):
    origem_grupo = 'paineis_sociais' if grupo == 'sociais' else grupo
    return previa / origem_grupo / f'{id}.html', base / 'templates' / grupo / f'{id}.html'

def valida(id, dados, formulario=True):
    try:
        html = dados.decode('utf-8')
    except UnicodeDecodeError:
        raise ValueError(f'{id}: HTML não é UTF-8')
    if not 1 <= len(dados) <= 32768 or '\0' in html or '{{SSID}}' not in html:
        raise ValueError(f'{id}: tamanho, NUL ou marcador inválido')
    if formulario and not all(x in html for x in ('method="post"', 'action="/', 'name="password"')):
        raise ValueError(f'{id}: formulário inválido')

temas = json.loads((previa / 'portal_temas.json').read_text())
paineis = json.loads((previa / 'paineis_sociais.json').read_text())
pares = [origem_destino(t['id'], 'roteadores') for t in temas]
pares += [origem_destino(p['id'], 'sociais') for p in paineis]
pares.append((previa / 'portal_splash_modelo.html', base / 'templates' / 'splash.html'))
origens = []
for origem, destino in pares:
    if origem.exists():
        if not origem.is_file() or origem.is_symlink():
            parser.error(f'origem inválida: {origem}')
        dados = origem.read_bytes()
        origens.append(origem)
    else:
        if not destino.is_file() or destino.is_symlink():
            parser.error(f'template ausente no repositório e no pendrive: {destino.name}')
        dados = destino.read_bytes()
    valida(destino.stem, dados, formulario=destino.name != 'splash.html')
    destino.parent.mkdir(exist_ok=True)
    if destino.parent.is_symlink() or not destino.parent.resolve().is_relative_to(raiz):
        parser.error(f'destino fora do pendrive: {destino.parent}')
    if destino.is_symlink():
        parser.error(f'atalho não é aceito: {destino}')
    temporario = destino.with_name(f'.{destino.name}.cyberdeck-tmp')
    criado = False
    try:
        with temporario.open('xb') as f:
            criado = True
            f.write(dados)
            f.flush()
            os.fsync(f.fileno())
        os.replace(temporario, destino)
    finally:
        if criado:
            temporario.unlink(missing_ok=True)
    if destino.read_bytes() != dados:
        raise RuntimeError(f'falha ao conferir {destino}')

historico = base / 'credenciais' / 'capturas.jsonl'
if historico.is_symlink():
    parser.error(f'atalho não é aceito: {historico}')
with historico.open('ab') as f:
    f.flush()
    os.fsync(f.fileno())
if args.mover:
    for origem in origens:
        origem.unlink()
    for pasta in (previa / 'roteadores', previa / 'paineis_sociais'):
        try:
            pasta.rmdir()
        except OSError:
            pass
print(f'{len(pares)} templates verificados em {base / "templates"}')
print(f'Histórico: {base / "credenciais" / "capturas.jsonl"}')
