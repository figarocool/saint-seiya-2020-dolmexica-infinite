# immagini.py : legge le immagini e le animazioni di un personaggio MUGEN (SFF versione 1, AIR, ACT) e scrive SFF nuovi.
import io, os, re, struct
import numpy as np
from PIL import Image


def leggi_testo(percorso):
    return open(percorso, encoding='latin1').read()


def trova(cartella, nome):
    """Percorso vero di un file, senza badare a maiuscole e barre di Windows."""
    p = cartella
    for pezzo in nome.strip().strip('"').replace('\\', '/').split('/'):
        if pezzo in ('', '.'):
            continue
        if pezzo == '..':
            p = os.path.dirname(p)
            continue
        uguale = [x for x in os.listdir(p) if x.lower() == pezzo.lower()] if os.path.isdir(p) else []
        if not uguale:
            return None
        p = os.path.join(p, uguale[0])
    return p


def valore(testo, chiave):
    m = re.search(r'(?im)^[ \t]*' + re.escape(chiave) + r'[ \t]*=[ \t]*([^;\r\n]*)', testo)
    return m.group(1).strip().strip('"') if m else ''


class Personaggio:
    def __init__(self, percorso):
        self.cartella = os.path.dirname(percorso)
        self.testo = leggi_testo(percorso)
        file = lambda k: trova(self.cartella, valore(self.testo, k)) if valore(self.testo, k) else None
        self.dati = open(file('sprite'), 'rb').read()
        self.air = leggi_testo(file('anim'))
        self.versione = self.dati[15]
        self.tavolozza = None
        for n in range(1, 13):
            act = file('pal%d' % n)
            if act and os.path.isfile(act):
                b = open(act, 'rb').read()[:768]
                # nei file ACT i colori sono in ordine inverso
                self.tavolozza = b''.join(b[i * 3:i * 3 + 3] for i in range(255, -1, -1))
                break
        self.elenco = self._elenco() if self.versione == 1 else {}

    def _elenco(self):
        d = self.dati
        o = struct.unpack_from('<I', d, 24)[0]
        voci, tavolozza, prima = [], self.tavolozza, True
        while o and o + 32 < len(d):
            seg, lungo, ax, ay, g, n, legata, come = struct.unpack_from('<IIhhHHHB', d, o)
            corpo = d[o + 32:seg if seg > o else len(d)]
            if lungo and len(corpo) > 128:
                sua = corpo[-768:] if corpo[-769:-768] == b'\x0c' else None
                if prima:
                    tavolozza = self.tavolozza or sua
                elif not come and sua:
                    tavolozza = sua
                voci.append((g, n, ax, ay, corpo, tavolozza))
                prima = False
            elif legata < len(voci):
                voci.append((g, n, ax, ay) + voci[legata][4:])
            else:
                voci.append(None)
            if seg <= o:
                break
            o = seg
        r = {}
        for v in voci:
            if v:
                r.setdefault((v[0], v[1]), v)
        return r

    def immagine(self, g, n):
        v = self.elenco.get((g, n))
        if not v:
            return None
        im = Image.open(io.BytesIO(v[4]))
        if im.mode not in ('P', 'L'):
            return None
        return np.asarray(im).copy(), v[5], v[2], v[3]

    def azioni(self):
        r, ora = {}, None
        for riga in self.air.splitlines():
            riga = riga.split(';')[0].strip()
            m = re.match(r'(?i)\[begin action\s+(-?\d+)', riga)
            if m:
                ora = r.setdefault(int(m.group(1)), [])
                continue
            m = re.match(r'(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*(?:,\s*(\w*))?\s*(?:,\s*(\w*))?', riga)
            if m and ora is not None:
                ora.append(tuple(int(m.group(i)) for i in range(1, 6)) + ((m.group(6) or '').upper(), (m.group(7) or '').upper()))
        return r


def _pcx(indici, tavolozza):
    h, w = indici.shape
    largo = w + (w & 1)
    fuori = bytearray(struct.pack('<BBBBHHHHHH', 10, 5, 1, 8, 0, 0, w - 1, h - 1, w, h) + bytes(48) + struct.pack('<BBHH', 0, 1, largo, 1) + bytes(58))
    for riga in indici:
        riga = riga.tobytes() + (b'\0' if w & 1 else b'')
        i = 0
        while i < largo:
            n = 1
            while i + n < largo and n < 63 and riga[i + n] == riga[i]:
                n += 1
            if n > 1 or riga[i] >= 0xC0:
                fuori.append(0xC0 | n)
            fuori.append(riga[i])
            i += n
    return bytes(fuori) + b'\x0c' + bytes(tavolozza)


def scrivi_sff(percorso, immagini):
    """immagini: (gruppo, numero, asse x, asse y, indici, tavolozza); il colore 0 e' trasparente."""
    b = bytearray(b'ElecbyteSpr\0' + bytes([0, 1, 0, 1]) + struct.pack('<III', len({i[0] for i in immagini}), len(immagini), 512) + struct.pack('<IB', 32, 0))
    b += bytes(512 - len(b))
    for k, (g, n, ax, ay, indici, tavolozza) in enumerate(immagini):
        p = _pcx(indici, tavolozza)
        segue = 0 if k == len(immagini) - 1 else len(b) + 32 + len(p)
        b += struct.pack('<IIhhHHHB', segue, len(p), ax, ay, g, n, 0, 0) + bytes(13) + p
    open(percorso, 'wb').write(b)


def a_tavolozza(im):
    """Immagine a colori -> 255 colori, lasciando libero lo 0."""
    q = im.convert('RGB').quantize(255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    t = (q.getpalette() + [0] * 768)[:765]
    return (np.asarray(q) + 1).astype(np.uint8), bytes([255, 0, 255]) + bytes(t)
