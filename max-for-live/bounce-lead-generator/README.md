# Bounce Lead Generator (Max for Live MIDI Device)

Ein generatives MIDI-Tool für Ableton Live, das automatisch Lead-Melodien
im Bounce/Big-Room-Stil erzeugt — angelehnt an den Charakter von Mika
Heggemann Tracks wie "Don't Stop", "Discotheque" und "Music Never Lies"
(synkopierte 16tel-Hooks, energiegeladene Wiederholung, gelegentliche
Oktav-Sprünge als Akzent).

**Wichtig zur Einordnung:** Dies ist kein Analyse-Tool, das reale Melodien
von Mika Heggemann kopiert oder transkribiert — ich habe die Original-Songs
nicht abgehört/transkribiert. Der Generator baut stattdessen auf
genre-typischen Merkmalen von deutschem Bounce/Big-Room auf (Tempo,
Tonleiter, Rhythmik-Template, Wiederholungsstruktur) und erzeugt daraus
eigene, zufällige Motive. Er klingt "in diese Richtung", ist aber kein
Klon eines bestimmten Songs.

## Dateien

- `Bounce Lead Generator.amxd` — das Max for Live Device (MIDI-Generator)
- `bounce_lead_generator.js` — die Kernlogik (Skalen, Rhythmus-Template,
  Motiv-Generierung, Tempo-Sync über die Live API)

## Funktionsweise

- Ein synkopiertes 16tel-Raster (2 Takte) definiert, an welchen Schritten
  typischerweise ein Hit fällt (Bounce-typische Off-Beat-Muster um den
  Four-on-the-Floor-Puls).
- Beim Laden bzw. per "regenerate" wird ein neues Motiv erzeugt: ein
  begrenzter Random-Walk über die gewählte Tonleiter, damit die Linie
  hook-artig/singbar bleibt statt wild zu springen.
- Pro aktivem Schritt entscheidet der Density-Regler, ob tatsächlich eine
  Note gespielt wird; der Leap-Regler sorgt für gelegentliche
  Oktav-artige Akzentsprünge (typisch für Drop-Hooks).
- Notenlängen werden legato bis zum nächsten Hit berechnet, skaliert mit
  dem Gate-Regler, und über die Live API (`LiveAPI("live_set")`, Property
  `tempo`) exakt an das aktuelle Live-Tempo angepasst.

## Bedienelemente

| Regler | Bereich | Bedeutung |
|---|---|---|
| Run | 0/1 | Startet/stoppt den 16tel-Taktgeber (tempo-synchron zu Live) |
| Regenerate | Klick | Erzeugt ein neues Zufallsmotiv (Klangfarbe bleibt, Melodie ändert sich) |
| Root | 0–11 | Grundton (0=C, 1=C#, … 11=B) |
| Scale | 0–3 | 0=Natural Minor, 1=Phrygian Dominant, 2=Minor Pentatonic, 3=Dorian |
| Octave | ~3–6 | Basis-Oktave der Melodie |
| Density | 0–100 % | Wie voll das Riff ist (niedrig = spärlicher, hoch = dichter Hook) |
| Leap Chance | 0–100 % | Wahrscheinlichkeit für Oktav-Akzentsprünge |
| Bar Length | 1 oder 2 | Motivlänge in Takten, bevor es sich wiederholt |
| Gate % | 0–100 % | Notenlänge relativ zur Lücke bis zur nächsten Note (Legato-Grad) |

Alle Regler senden ihre Werte live an die JS-Logik, Änderungen wirken
sofort beim nächsten Schritt (außer Scale/Bar Length, die zusätzlich ein
neues Motiv triggern, damit die Struktur konsistent bleibt).

## Installation

1. `Bounce Lead Generator.amxd` und `bounce_lead_generator.js` **im selben
   Ordner** in deine Ableton User Library kopieren, z. B.:
   - macOS: `~/Music/Ableton/User Library/Presets/MIDI Effects/Max MIDI Effect/`
   - Windows: `Documents\Ableton\User Library\Presets\MIDI Effects\Max MIDI Effect\`
2. In Live die Bibliothek aktualisieren (Rechtsklick auf "User Library" →
   "Refresh" bzw. Browser neu öffnen).
3. Auf einer **MIDI-Spur vor einem Instrument** (z. B. Operator, Wavetable,
   Sampler) das Device einfügen.
4. "Run" aktivieren → das Device generiert live Noten, die vom
   nachgeschalteten Instrument gespielt werden.

## Wenn das Device beim Öffnen einen Fehler zeigt

Diese `.amxd`-Datei wurde als Text/JSON von Hand erstellt (nicht aus Max
selbst exportiert). Falls Live/Max beim Laden meldet, dass etwas fehlt:

1. Datei-Endung testweise auf `.maxpat` ändern und in Max (Standalone oder
   über ein leeres "Max MIDI Effect"-Device in Live) öffnen.
2. Fehlende/unbekannte Objekte im Max-Editor reparieren (Rot markierte
   Objekt-Boxen zeigen an, was fehlschlägt).
3. Über Max "File → Save a Copy As…" wieder als `.amxd` speichern.

Gib mir gerne Bescheid, was genau Max meldet — dann passe ich die Datei
direkt an.

## Ideen für Erweiterungen

- `live.dial` / `live.numbox` statt einfacher Zahlenfelder verwenden, damit
  die Regler in Live automatisierbar/mappbar sind (Macro-Knöpfe, Automation).
- Ein "Capture to Clip"-Button, der die generierten Noten per Live API in
  ein ausgewähltes Clip-Slot schreibt (statt nur live zu spielen).
- Analyse eigener Referenz-MIDI-Dateien, um das Rhythmus-Template und die
  Intervall-Statistik direkt aus echtem Material abzuleiten, statt aus
  einem generischen Genre-Template.
