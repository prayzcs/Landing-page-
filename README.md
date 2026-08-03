# Alucci — Booking Landing Page

Vollständig funktionsfähige, responsive Landing Page für Booking-Anfragen
von Promotern/Veranstaltern. Reines HTML/CSS/JS, kein Build-Prozess nötig.

## Struktur

- `index.html` — Seiteninhalt (Hero, About, Mixes, Gallery, Events, Booking-Formular, Footer)
- `styles.css` — Dark/Club-Neon Design, vollständig responsive
- `script.js` — Navigation, Scroll-Animationen, Formular-Validierung & -Versand
- `assets/` — Ordner für eigene Fotos (Portrait, Gallery-Bilder)

## Setup

1. **Künstlername**: Aktuell auf `Alucci` gesetzt (Titel, Hero, Logo, Footer,
   About-Text in `index.html`). Bei Bedarf dort einfach ersetzen.

2. **Booking-Formular aktivieren** (Formspree, kostenlos):
   - Account auf [formspree.io](https://formspree.io) erstellen
   - Neues Formular anlegen, eigene E-Mail-Adresse hinterlegen
   - Die erhaltene Endpoint-URL (`https://formspree.io/f/xxxxxxx`) in
     `script.js` bei `FORMSPREE_ENDPOINT` eintragen
   - Ohne diesen Schritt zeigt das Formular beim Absenden einen Hinweis an,
     dass es noch nicht eingerichtet ist.

3. **Bilder ergänzen**: Eigene Dateien in `assets/` ablegen:
   - `dj-photo.jpg` (Portrait im About-Bereich)
   - `gallery-1.jpg` … `gallery-6.jpg` (Gallery-Grid)
   - Fehlen Bilder, zeigt die Seite automatisch einen dezenten Platzhalter
     an, statt kaputt auszusehen.

4. **Mixes einbinden**: Im `#mixes`-Bereich in `index.html` die
   SoundCloud-`iframe`-Links durch deine eigenen Track-/Playlist-Links
   ersetzen (oder gegen Spotify-Embeds tauschen).

5. **Social-Links & Kontaktdaten**: `href="#"`-Platzhalter im Hero und
   Footer sowie E-Mail/Telefon im Booking-Bereich anpassen.

6. **Events pflegen**: Die drei Beispiel-Termine im `#events`-Bereich durch
   echte Tour-Daten ersetzen oder Einträge duplizieren/entfernen.

## Features

- Vollständig responsive (Desktop, Tablet, Mobile mit Hamburger-Menü)
- Sticky Navigation mit Scroll-Hintergrund
- Scroll-Reveal-Animationen & animierte Statistik-Zähler
- Barrierearmes, validiertes Booking-Formular mit Live-Fehlermeldungen,
  Honeypot-Spamschutz und Lade-/Erfolgs-/Fehlerstatus
- Kein Framework, keine Abhängigkeiten außer Google Fonts

## Lokal testen

Da die Seite reines HTML/CSS/JS ist, reicht ein einfacher lokaler Server:

```bash
python3 -m http.server 8000
```

Danach im Browser `http://localhost:8000` öffnen.

## Deployment

Die Seite kann direkt auf jedem statischen Hosting-Anbieter veröffentlicht
werden, z. B. GitHub Pages, Netlify, Vercel oder Cloudflare Pages — einfach
`index.html`, `styles.css`, `script.js` und `assets/` hochladen.
