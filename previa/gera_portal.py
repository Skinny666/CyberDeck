import argparse
import json
import os
from pathlib import Path

raiz = Path(__file__).parent
SSID_EXEMPLO = 'MinhaRede_2'
parser = argparse.ArgumentParser(description='Gera metadados e prévias a partir dos templates no pendrive')
parser.add_argument('usb', nargs='?', default=os.environ.get('CYBERDECK_USB'), help='raiz montada do pendrive (ou CYBERDECK_USB)')
args = parser.parse_args()
if not args.usb:
    parser.error('informe a raiz do pendrive ou defina CYBERDECK_USB')
templates = Path(args.usb).expanduser() / 'cyberdeck' / 'templates'
if not templates.is_dir():
    parser.error(f'pasta não encontrada: {templates}')

def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

def valida(id, html, formulario=True):
    assert '{{SSID}}' in html, f'{id}: falta {{{{SSID}}}}'
    if formulario:
        assert 'method="post"' in html and 'action="/' in html and 'name="password"' in html, f'{id}: formulario'
    assert len(html.encode()) <= 32768, f'{id}: template excede 32768 bytes'

temas = json.loads((raiz / 'portal_temas.json').read_text())
paineis = json.loads((raiz / 'paineis_sociais.json').read_text())
saida = ['// gerado por ../previa/gera_portal.py; HTML fica no pendrive', '#pragma once', '']
saida.append('struct PortalTema {')
saida.append('  const char *id;')
saida.append('  const char *nome;')
saida.append('  const char *arquivo;')
saida.append('};')
saida.append('')
itens_temas = []
for t in temas:
    arquivo = templates / 'roteadores' / f"{t['id']}.html"
    html = arquivo.read_text().strip()
    valida(t['id'], html)
    caminho = f"/cyberdeck/templates/roteadores/{t['id']}.html"
    itens_temas.append((t['id'], t['nome'], caminho))
    (raiz / f"portal_{t['id']}.html").write_text(html.replace('{{SSID}}', SSID_EXEMPLO))
saida.append('static const PortalTema PORTAL_TEMAS[] = {')
for id, nome, caminho in itens_temas:
    saida.append(f'  {{{cstr(id)}, {cstr(nome)}, {cstr(caminho)}}},')
saida.append('};')
saida.append(f'static const uint8_t PORTAL_TEMAS_N = {len(itens_temas)};')
saida.append('')

regras_oui = []
for i, t in enumerate(temas):
    for o in t['ouis']:
        cond = ' && '.join(f'm[{j}] == 0x{x}' for j, x in enumerate(o.split(':')))
        regras_oui.append(f'  if ({cond}) return {i};')
saida.append('static uint8_t temaPortalPorOui(const uint8_t *m) {')
saida.extend(regras_oui)
saida.append('  return 255;')
saida.append('}')
saida.append('')

regras_ssid = []
for i, t in enumerate(temas):
    for p in t['padroes']:
        regras_ssid.append(f'  if (contemCi(s, "{p}")) return {i};')
saida.append('static uint8_t temaPortalPorSsid(const char *s) {')
saida.extend(regras_ssid)
saida.append('  return 255;')
saida.append('}')
saida.append('')

saida.append('struct PortalPainel {')
saida.append('  const char *id;')
saida.append('  const char *nome;')
saida.append('  const char *arquivo;')
saida.append('};')
saida.append('')
itens_paineis = []
for p in paineis:
    arquivo = templates / 'sociais' / f"{p['id']}.html"
    html = arquivo.read_text().strip()
    valida(p['id'], html)
    caminho = f"/cyberdeck/templates/sociais/{p['id']}.html"
    itens_paineis.append((p['id'], p['nome'], caminho))
    (raiz / f"portal_{p['id']}.html").write_text(html.replace('{{SSID}}', SSID_EXEMPLO))
saida.append('static const PortalPainel PAINEIS_SOCIAIS[] = {')
for pid, nome, caminho in itens_paineis:
    saida.append(f'  {{{cstr(pid)}, {cstr(nome)}, {cstr(caminho)}}},')
saida.append('};')
saida.append(f'static const uint8_t PAINEIS_SOCIAIS_N = {len(itens_paineis)};')
saida.append('')

ssids = json.loads((raiz / 'ssids_fixos.json').read_text())
saida.append('static const char *const SSIDS_FIXOS[] = {')
saida.append('  ' + ', '.join(cstr(s) for s in ssids))
saida.append('};')
saida.append(f'static const uint8_t SSIDS_FIXOS_N = {len(ssids)};')
saida.append('')

splash_modelo = (templates / 'splash.html').read_text()
valida('splash', splash_modelo, formulario=False)
saida.append('static const char PORTAL_SPLASH_ARQUIVO[] = "/cyberdeck/templates/splash.html";')
saida.append('')
(raiz / 'portal_splash.html').write_text(splash_modelo.replace('{{SSID}}', SSID_EXEMPLO))

(raiz.parent / 'firmware' / 'src' / 'portal_gerado.h').write_text('\n'.join(saida))
links = ''.join(f'<li><a href="portal_{t["id"]}.html">{t["nome"]}</a></li>' for t in temas)
links_paineis = ''.join(f'<li><a href="portal_{p["id"]}.html">{p["nome"]}</a></li>' for p in paineis)
(raiz / 'portal_index.html').write_text(
    '<!doctype html><html lang="pt-BR"><meta charset="utf-8">'
    '<meta name="viewport" content="width=device-width,initial-scale=1">'
    '<title>Painéis do Portal</title>'
    '<body style="font:16px -apple-system,system-ui;max-width:360px;margin:40px auto;padding:0 20px">'
    '<h1 style="font-weight:600">Painéis do Portal</h1>'
    '<h2 style="font-weight:600">Acesso</h2><ul style="line-height:2"><li><a href="portal_splash.html">Escolha de conta (Google, Facebook, Instagram)</a></li></ul>'
    f'<h2 style="font-weight:600">Roteadores</h2><ul style="line-height:2">{links}</ul>'
    f'<h2 style="font-weight:600">Sociais</h2><ul style="line-height:2">{links_paineis}</ul></body></html>')
print(f'{len(temas)} painéis de roteador, {len(paineis)} sociais, splash e {len(ssids)} SSIDs gerados')
