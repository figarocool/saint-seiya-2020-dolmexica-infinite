#!/usr/bin/env python3
"""aggiungi-filmati.py assets raccolta sfondi
Aggiunge al gioco i filmati che mancano e le voci italiane. Sostituisce i file, non tiene doppioni.
  assets    cartella dei dati del gioco
  raccolta  cartella "Chars" della raccolta "MUGEN SAINT SEIYA 96 CHARS"
  sfondi    foto 960x544 dei livelli vuoti, "<livello>.ppm", e "cascata.ppm" presa dal filmato di Sirio
Le frasi dei finali stanno in dolmexica/storietradotte.cpp, cosi' seguono la lingua del gioco."""
import os, re, shutil, struct, sys
from PIL import ImageDraw, ImageFont
from immagini import *

ASSETS, RACCOLTA, SFONDI = (os.path.abspath(x) for x in sys.argv[1:4])
CHARS = os.path.join(ASSETS, 'chars')
LETTERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'vita', 'dati', 'font', 'riserva.ttf')
N = 'Update 2.0/Bronze Saints/'
fatti = []	# file cambiati, da copiare sulla console

# cavaliere: sfondo, musica e versioni con l'animazione di vittoria (0 = resta in guardia)
FINALI = {
    'pegasus': ('arena(normal)', 'saintseiya.mp3', {'Bronze Saints/Seiya de Pegaso/Seiya de Pegaso.def': 182, N + 'Furious Seiya/Furious Seiya.def': 180, N + 'PegasusAdd/PegasusAdd.def': 181, N + 'Seiya Sagitario/Seiya Sagitario.def': 0, N + 'Seiya Sin Casco/Seiya Sin Casco.def': 182, N + 'Seiya de Pegaso II/Seiya de Pegaso II.def': 181, N + 'Seiya de Pegaso III/Seiya de Pegaso III.def': 181, N + 'Seiya de Pegaso v3/Seiya de Pegaso v3.def': 181, N + 'seiyadivin 2/seiyadivin 2.def': 181}),
    'sirio': ('cascata', 'AB_Fenril_Falls.mp3', {N + 'Shiryu Divino/Shiryu Divino.def': 180, N + 'Shiryu de Libra/Shiryu de Libra.def': 0, N + 'Shiryu del Dragon II/Shiryu del Dragon II.def': 180, N + 'Sirio2/Sirio2.def': 184}),
    'cristal': ('ghiacci', 'asgardFrozenFalls.mp3', {N + 'Crystal/Crystal.def': 180, N + 'Hyoga de Acuario/Hyoga de Acuario.def': 180, N + 'Hyoga del Cisne III/Hyoga del Cisne III.def': 180, N + 'cisne/cisne.def': 180}),
    'andromeda': ('SA_Beach', 'muerte athena.MP3', {'Bronze Saints/shun/shun.def': 182, N + 'Shun de Andromeda III/Shun de Andromeda III.def': 180, N + 'Shun de Virgo/Shun de Virgo.def': 181, N + 'Shun2/Shun2.def': 180, N + 'Shun de Hades/Shun de Hades.def': 0}),
    'phoenix': ('AB_Hagen_Cave', 'AB_Hagen_Cave.mp3', {'Bronze Saints/ikki/ikki.def': 181, N + 'Ikki de Leo/Ikki de Leo.def': 0, N + 'Ikki del Fenix II/Ikki del Fenix II.def': 181}),
    'mur': ('jamir', 'saintseiya.mp3', {'GoldenSaints/mu/mu.def': 0}),
    'toro': ('torneo g', 'coliseo-santuario.mp3', {'GoldenSaints/aldebaran/aldebaran.def': 180}),
    'gemini': ('VP_Atlach', 'VP_Atlach.mp3', {'GoldenSaints/saga/saga.def': 0}),
    'cancer': ('HS_Acheron', 'HS_Acheron.mp3', {'GoldenSaints/cancer/cancer.def': 181}),
    'ioria': ('stage-garde', 'coliseo-santuario.mp3', {'GoldenSaints/Aioria/Aioria.DEF': 0}),
    'virgo': ('AB_Polaris_Throne', 'HS_Giudecca_Throne.mp3', {'GoldenSaints/Shaka de Virgo/Shaka de Virgo.def': 0}),
    'libra': ('cascata sola', 'AB_Fenril_Falls.mp3', {'GoldenSaints/dohko/dohko.def': 0, 'Update 2.0/Varius/DohkoV 2/DohkoV 2.def': 0}),
    'scorpio': ('stage-garde2', 'ARGOL.mp3', {'GoldenSaints/Milo2/milo2.def': 181}),
    'micene': ('stelle', 'saintseiya.mp3', {'GoldenSaints/Aioros de Sagitario/Aioros de Sagitario.def': 0}),
    'capricorn': ('stage-garde3', 'pandemonium.mp3', {'GoldenSaints/shura/shura.def': 180}),
    'acquarius': ('ghiacci', 'asgardFrozenFalls.mp3', {'GoldenSaints/camus/Camus.def': 0}),
    'fish': ('HS_Eurydice_Garden', 'muerte athena.MP3', {'GoldenSaints/Afrodita28/Afrodita.def': 190}),
}

# autori scritti in modo troppo lungo per la riga dei titoli
AUTORI = {
    'ElRoSSo': 'ElRoSSo, Gouketsu',
    'Sprites: Claudio Ricci': 'Claudio Ricci (MIM), Sarednab, Gouketsu, Tux',
    'original Shiryu1': 'Chrystian Cattaneo (cheitta), Mu, ARIES.A',
    'SAGA_DE_GEMINIS': 'SAGA_DE_GEMINIS, sS_Shaka_Ss',
    'Gabriel': 'Gabriel, Esgrac',
    'ShiryuD,': 'ShiryuD, SAGA',
}

# filmati della raccolta: personaggio nostro, cartella della raccolta, filmato, musica, tavolozze da rimettere a posto
RACCOLTI = [
    (N + 'seiya/seiya.def', 'SS Pegasus', 'intro', 'seiyaintro.def', 'sound/saintseiya.mp3', False),
    (N + 'seiya/seiya.def', 'SS Pegasus', 'ending', 'seiyaending.def', 'sound/saintseiya.mp3', False),
    ('Bronze Saints/Hyoga del Cisne II/Hyoga del Cisne II.def', 'SS Crystal', 'intro', 'hyogaintro.def', 'sound/asgardFrozenFalls.mp3', False),
    ('Bronze Saints/Hyoga del Cisne II/Hyoga del Cisne II.def', 'SS Crystal', 'ending', 'hyogaending.def', 'sound/asgardFrozenFalls.mp3', False),
    ('GoldenSaints/mu/mu.def', 'SS Mur', 'intro', 'ariesintro.def', None, False),
    (N + 'Shun de Andromeda III/Shun de Andromeda III.def', 'SS Andromeda Hades/Filme/Intro', 'intro', 'andromeda_hades.def', None, False),
    ('Asgard/Fenrill de Ariotto Epsilon/Fenrill de Ariotto Epsilon.def', 'SS Luxor 2', 'intro', 'intro.def', None, False),
    (N + 'Ikki del Fenix II/Ikki del Fenix II.def', 'SS Phoenix', 'intro', 'PhoenixIntro.def', 'sound/nettuno.mp3', True),
]

# voci italiane dello stesso personaggio: nostro, cartella della raccolta
# (nei primi tre le mosse chiamavano suoni che nel nostro file mancavano)
VOCI = [
    ('SilverSaints/shina/shina.def', 'SS Tisifone'),
    ('PoseidonSaints/kanon/Kanon.def', 'SS Kanon'),
    ('Bronze Saints/jabu/jabu.def', 'SS Asher'),
    ('SilverSaints/capella/capella.def', 'SS Agape'),
    ('Asgard/Fenrill de Ariotto Epsilon/Fenrill de Ariotto Epsilon.def', 'SS Luxor 2'),
]


def scrivi(percorso, dati):
    if os.path.exists(percorso) and open(percorso, 'rb').read() == dati:
        return
    open(percorso, 'wb').write(dati)
    fatti.append(os.path.relpath(percorso, ASSETS))


def libero(cartella, nome):
    """Il nome da usare: se c'e' gia' un file protetto dalla scrittura non si tocca, si scrive accanto."""
    p = os.path.join(cartella, nome)
    return 'filmato_' + nome if os.path.exists(p) and not os.access(p, os.W_OK) else nome


def personaggio(nome):
    p = trova(CHARS, nome)
    if not p:
        sys.exit('manca ' + nome)
    return p


def collega(percorso, quale, filmato):
    """Scrive nel personaggio "intro.storyboard" o "ending.storyboard"."""
    t = open(percorso, encoding='latin1', newline='').read()
    capo = '\r\n' if '\r\n' in t else '\n'
    riga = quale + '.storyboard = ' + filmato
    nuovo, n = re.subn(r'(?im)^[ \t]*' + quale + r'\.storyboard[ \t]*=[^\r\n]*', lambda m: riga, t, count=1)
    if not n:
        nuovo, n = re.subn(r'(?im)^([ \t]*\[arcade\][^\r\n]*)', lambda m: m.group(1) + capo + riga, t, count=1)
    if not n:
        nuovo = t.rstrip() + capo + capo + '[Arcade]' + capo + riga + capo
    scrivi(percorso, nuovo.encode('latin1'))


def immagine_di_storia(percorso, gruppo, numero):
    d = open(percorso, 'rb').read()
    o, tavolozza = struct.unpack_from('<I', d, 24)[0], None
    while o and o + 32 < len(d):
        segue, lungo, ax, ay, g, n = struct.unpack_from('<IIhhHH', d, o)
        if lungo:
            im = Image.open(io.BytesIO(d[o + 32:segue or len(d)]))
            if d[o + 18] and tavolozza and im.mode in 'PL':	# usa i colori dell'immagine di prima
                im = Image.frombytes('P', im.size, im.tobytes())
                im.putpalette(tavolozza)
            elif im.mode == 'P':
                tavolozza = im.getpalette()
            if (g, n) == (gruppo, numero):
                return im.convert('RGB')
        o = segue


def sfondo(nome):
    if nome == 'ghiacci':
        im = immagine_di_storia(os.path.join(RACCOLTA, 'SS Crystal', 'hyogaintro.sff'), 1, 1).crop((0, 0, 427, 240))
    elif nome == 'stelle':
        im = immagine_di_storia(os.path.join(RACCOLTA, 'SS Pegasus', 'seiyaintro.sff'), 2, 0).crop((160, 0, 587, 240))
    elif nome == 'cascata':
        im = Image.open(os.path.join(SFONDI, 'cascata.ppm')).convert('RGB').crop((115, 69, 960, 544))
    elif nome == 'cascata sola':	# senza il Vecchio Maestro
        im = Image.open(os.path.join(SFONDI, 'cascata.ppm')).convert('RGB').crop((115, 221, 690, 544))
    elif nome == 'jamir':
        im = immagine_di_storia(trova(CHARS, 'Update 2.0/Varius/kikijamir/kikiintro.sff'), 0, 3).crop((0, 45, 320, 225))
    else:
        im = Image.open(os.path.join(SFONDI, nome + '.ppm')).convert('RGB')
        if nome == 'HS_Eurydice_Garden':
            im = im.crop((0, 200, 611, 544))	# senza Euridice
    return im.resize((427, 240), Image.LANCZOS)


def riquadro():
    """Il riquadro delle frasi, uguale a quello dei filmati originali; le parole le scrive il gioco."""
    im = Image.new('RGB', (258, 50), (0xE2, 0xE2, 0xC2))
    g = ImageDraw.Draw(im)
    for k, c in enumerate([(150, 190, 168), (208, 236, 214), (208, 236, 214), (150, 190, 168), (104, 128, 112)]):
        g.rectangle((k, k, 257 - k, 49 - k), outline=c)
    return a_tavolozza(im)


def titoli(autore):
    im = Image.new('RGB', (427, 240), (0, 0, 0))
    g = ImageDraw.Draw(im)
    for inizio, nome in AUTORI.items():
        if autore.startswith(inizio):
            autore = nome
    autore = re.sub(r'\S+@\S+', '', autore)
    autore = re.sub(r'\s+', ' ', re.sub(r'[^\w .,&()\'-]', ' ', autore)).strip(' -.,') or 'autore sconosciuto / unknown author'
    if len(autore) > 58:
        autore = autore[:58].rsplit(' ', 1)[0] + '...'
    for y, testo, punti in ((150, autore, 13), (205, 'Saint Seiya - Masami Kurumada', 11)):
        g.text((213, y), testo, font=ImageFont.truetype(LETTERE, punti), fill=(200, 200, 200), anchor='mm')
    return a_tavolozza(im)


def finale(cavaliere, nome, vittoria, fondo, musica):
    percorso = personaggio(nome)
    p = Personaggio(percorso)
    azioni = p.azioni()
    sff = 'finale_%s.sff' % cavaliere
    immagini = [(0, 0, 53, 0) + fondo] + [(1, k, 0, 0) + riquadro() for k in range(3)] + [(2, 0, 53, 0) + titoli(valore(p.testo, 'author'))]
    numeri, testo = {}, []

    def animazione(numero, azione, ferma):
        righe, ultima = ['[Begin Action %d]' % numero], None
        for g, n, x, y, tempo, giro, fusione in azione[:90]:
            if (g, n) not in numeri:
                im = p.immagine(g, n) if g >= 0 else None
                numeri[g, n] = None
                if im and im[1]:
                    numeri[g, n] = len(immagini)
                    immagini.append((10, len(immagini), im[2], im[3], im[0], im[1].ljust(768, b'\0')))
            if numeri[g, n] is None:
                continue
            ultima = '10,%d, %d,%d, %%d%s%s' % (numeri[g, n], x, y, ', ' + giro if giro or fusione else '', ', ' + fusione if fusione else '')
            righe.append(ultima % (max(1, tempo) if tempo > 0 else 6))
        if ferma and ultima:
            righe[-1] = ultima % -1	# finita la posa resta fermo cosi'
        testo.append('\n'.join(righe) + '\n')
        return len(righe) > 1

    if not animazione(10, azioni.get(0, []), False):
        print('SENZA IMMAGINI', nome)
        return
    posa = vittoria and animazione(11, azioni.get(vittoria, []), True)
    # -18: sullo schermo largo il MUGEN mostra i filmati un po' a destra, qui si rimettono al centro
    storia = ['; Finale aggiunto da noi: le immagini sono del personaggio e dei livelli del gioco', '[SceneDef]', 'spr = ' + sff, '']
    for k in range(3):
        storia += ['[Scene %d]' % (k + 1)]
        if not k:
            storia += ['fadein.time = 40', 'fadein.col = 0,0,0', 'bgm = sound/' + musica, 'bgm.loop = 1']
        if k == 2:
            storia += ['fadeout.time = 40', 'fadeout.col = 0,0,0']
        storia += ['clearcolor = 0,0,0', 'layerall.pos = -18,0', 'layer0.anim = 0', 'layer0.offset = 0,0',
                   'layer1.anim = %d' % (11 if posa and k == 2 else 10), 'layer1.offset = 160,222',
                   'layer2.anim = %d' % (1 + k), 'layer2.offset = 31,8', 'end.time = %d' % (420 if k == 2 else 330), '']
    storia += ['[Scene 4]', 'fadein.time = 30', 'fadein.col = 0,0,0', 'fadeout.time = 40', 'fadeout.col = 0,0,0', 'clearcolor = 0,0,0', 'layerall.pos = -18,0',
               'layer0.anim = 4', 'layer0.offset = 0,0', 'end.time = 330', '']
    storia += ['[Begin Action 0]', '0,0, 0,0, -1', ''] + sum((['[Begin Action %d]' % (1 + k), '1,%d, 0,0, -1' % k, ''] for k in range(3)), []) + ['[Begin Action 4]', '2,0, 0,0, -1', '']
    cartella = os.path.dirname(percorso)
    scrivi_sff('/dev/shm/finale.sff', immagini)
    scrivi(os.path.join(cartella, sff), open('/dev/shm/finale.sff', 'rb').read())
    os.remove('/dev/shm/finale.sff')
    scrivi(os.path.join(cartella, 'finale.def'), '\n'.join(storia + testo).encode('latin1'))
    collega(percorso, 'ending', 'finale.def')


def raccolto(nome, cartella, quale, filmato, musica, tavolozze):
    percorso = personaggio(nome)
    qui, la = os.path.dirname(percorso), trova(RACCOLTA, cartella)
    origine = trova(la, filmato)
    t = leggi_testo(origine)
    if musica:
        t = re.sub(r'(?im)^([ \t]*bgm[ \t]*=)[^\r\n]*', lambda m: m.group(1) + ' ' + musica, t)
    t = re.sub(r'(?im)^[ \t]*sprite[ \t]*=', 'spr =', t)	# il gioco conosce solo "spr"
    for v in re.findall(r'(?im)^[ \t]*bgm[ \t]*=[ \t]*([^;\r\n]*)', t):
        if trova(la, v) and '/' not in v and '\\' not in v:
            scrivi(os.path.join(qui, v.strip()), open(trova(la, v), 'rb').read())
        elif not trova(ASSETS, v):
            print('senza musica', filmato, v)
    immagini = valore(t, 'spr') or valore(t, 'sprite')
    b = bytearray(open(trova(la, immagini), 'rb').read())
    if tavolozze:	# ogni immagine ha la sua tavolozza, ma il file dice di usare quella di prima
        o = struct.unpack_from('<I', b, 24)[0]
        while o and o + 32 < len(b):
            b[o + 18] = 0
            o = struct.unpack_from('<I', b, o)[0]
    dati, filmato = bytes(b), os.path.basename(origine)
    gia = trova(qui, immagini)
    if not gia or open(gia, 'rb').read() != dati:
        nome_immagini = libero(qui, os.path.basename(gia or immagini))
        t = re.sub(r'(?im)^([ \t]*spr[a-z]*[ \t]*=)[^\r\n]*', lambda m: m.group(1) + ' ' + nome_immagini, t, count=1)
        scrivi(os.path.join(qui, nome_immagini), dati)
    filmato = libero(qui, filmato)
    scrivi(os.path.join(qui, filmato), t.encode('latin1'))
    collega(percorso, quale, filmato)


def suoni(percorso):
    b = open(percorso, 'rb').read()
    o, r = struct.unpack_from('<I', b, 20)[0], []
    while o and o + 16 <= len(b):
        segue, lungo, g, n = struct.unpack_from('<IIii', b, o)
        r.append((g, n, b[o + 16:o + 16 + lungo]))
        if segue <= o:
            break
        o = segue
    return r


def voci(nome, cartella):
    file = lambda p: trova(os.path.dirname(p), valore(leggi_testo(p), 'sound'))
    nostro = file(personaggio(nome))
    altro = {(g, n): d for g, n, d in suoni(file(trova(RACCOLTA, '%s/%s.def' % (cartella, cartella)))) if d}
    insieme = [(g, n, altro.pop((g, n), None) or d) for g, n, d in suoni(nostro)]
    insieme += [(g, n, d) for (g, n), d in altro.items()]
    b = bytearray(b'ElecbyteSnd\0' + bytes([0, 1, 0, 1]) + struct.pack('<II', len(insieme), 512))
    b += bytes(512 - len(b))
    for k, (g, n, d) in enumerate(insieme):
        b += struct.pack('<IIii', 0 if k == len(insieme) - 1 else len(b) + 16 + len(d), len(d), g, n) + d
    scrivi(nostro, bytes(b))


for cavaliere, (fondo, musica, versioni) in FINALI.items():
    immagine = a_tavolozza(sfondo(fondo))
    for nome, vittoria in versioni.items():
        finale(cavaliere, nome, vittoria, immagine, musica)
for r in RACCOLTI:
    raccolto(*r)
for v in VOCI:
    voci(*v)
elenco = os.path.join(ASSETS, '..', 'file-cambiati.txt')
tutti = set(open(elenco).read().split('\n')) if os.path.exists(elenco) else set()
open(elenco, 'w').write('\n'.join(sorted(tutti | set(fatti)) ).strip() + '\n')
print(len(fatti), 'file scritti,', round(sum(os.path.getsize(os.path.join(ASSETS, f)) for f in fatti) / 1e6, 1), 'MB')
