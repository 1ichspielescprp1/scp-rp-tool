# SCP-RP-Tool

# Alles vibecoded mit Claude Opus 5.6 aber alles opensource, kein virus 

Zählt mit, was du beim Durchsuchen findest. Zeigt Chancen, Karte und Weg.
Für Garry's Mod, SCP-RP. Windows 10 oder 11.

1. `SCP-RP-Tool.exe` unter [Releases](../../releases/latest) laden.
2. In einen eigenen Ordner legen und öffnen.
3. Beim Spielen offen lassen.

Beim ersten Start fragt das Tool, ob du das Menü im Spiel willst und mit welcher Taste. Vorgegeben ist Bild hoch.

### Tipp: Startoption `-condebug`

Damit schreibt Garry's Mod seine Konsole in die Datei `console.log`. Das Tool liest Meldungen vom Server dann Wort für Wort statt nur vom Bildschirm.

1. Steam > Bibliothek > Rechtsklick auf Garry's Mod > Eigenschaften.
2. Bei „Startoptionen“ `-condebug` eintragen.
3. Garry's Mod neu starten.

Es geht auch ohne, dann liest das Tool nur den Bildschirm. In der Datei steht auch der Chat. Das Tool liest sie nur auf deinem PC und verändert sie nicht.

Updates kommen von selbst beim Öffnen. An oder aus: Einstellungen > Updates. Mehr steht in der [Anleitung](Anleitung.txt).

## So arbeitet das Tool

- Es liest **nicht** den Arbeitsspeicher von Garry's Mod aus, so wie es Cheats tun.
- Es schleust nichts ins Spiel ein und drückt keine Tasten für dich. Nur `cl_showpos 1` trägt es in deine `autoexec.cfg` ein, wenn „Position immer an“ an ist.
- Was im Spiel passiert, erkennt es per Texterkennung vom Bildschirm. Dazu kommen die Konsolen-Datei von GMod (nur mit `-condebug`) und die öffentliche Server-Abfrage.
- Feste Infos wie Waffenwerte und Preise stammen aus den Lua-Dateien, die GMod beim Verbinden selbst auf deinen PC lädt.

Ob so ein Tool erlaubt ist, entscheidet jeder Server selbst. Frag im Zweifel vorher das Team.

## Selbst bauen

Der ganze Quellcode liegt in `src`. Du brauchst Windows und die [Visual Studio Build Tools 2022](https://visualstudio.microsoft.com/de/downloads/) mit C++. Dann `bauen.bat` öffnen, die fertige Datei liegt danach im Ordner `bau`.

Verwendete Werke und Lizenzen: [Lizenzen.txt](Lizenzen.txt). Kein offizielles Produkt der SCP Foundation oder eines Servers.
