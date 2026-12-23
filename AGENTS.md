# AGENTS.md

## Projektziel

Autarc LAN User Stats erfasst den Zustand von Geräten in einem lokalen
Netzwerk. Ein Arduino-Sketch scannt den konfigurierten IP-Bereich, erkennt
erreichbare Geräte und überträgt IP-, MAC- und Zeitinformationen an einen PHP-
Server. Der Server speichert die Daten in MySQL und stellt sie als
JSON- beziehungsweise Weboberfläche bereit.

Das Projekt ist ein wartungsorientiertes Legacy-System. Änderungen sollen
Funktionalität erhalten, Speicherbedarf begrenzen und die Geräteerreichbarkeit
ohne dauerhafte Blockierung verbessern.

## Architektur

- `autarc_lan_user_stats/` enthält den Arduino-Sketch
  `autarc_lan_user_stats.ino`, ICMP-Ping-Code und die Hardware-/EEPROM-
  Standardkonfiguration.
- `server/` enthält die PHP-Serverimplementierungen, Datenbankschema-/SQL-
  Dateien und optionales Klein-Microframework.
- `server/simon/03/` enthält die aktuell strukturierte API:
  Statistiken empfangen, Geräteinformationen lesen und Gerätenamen setzen.
- `server/simon/tests/` enthält PHP-Testskripte beziehungsweise manuelle
  HTTP-POST-Prüfungen.
- `useful_functions.c` enthält allgemeine Hilfsfunktionen.
- `README.md`, `architecture.svg` und `resources.md` beschreiben Aufbau und
  Referenzen.
- `server/Online_DB.sql` enthält die Datenbankstruktur für die Produktivseite.

### Datenfluss

1. Der Arduino berechnet beziehungsweise liest den zu scannenden IP-Bereich.
2. Das Board pingt die Adressen asynchron und liest die Antwort-MAC, falls
   verfügbar.
3. Gefundene Geräte und offline gesammelte IPs werden als JSON per POST an
   `/ping_result/add` gesendet.
4. PHP validiert/übernimmt die Daten in MySQL.
5. Statistik-, Netzwerk- und Gerätekarten werden über die vorhandenen
   JSON-Endpunkte abgefragt.

Die Datenübertragung muss auch bei einem nicht erreichbaren oder langsamen
Server begrenzt werden. Rekursion, unbegrenzte Wartezeiten und Stack-wachsende
Retry-Funktionen sind auf dem Arduino zu vermeiden.

## Hardware und Einschränkungen

- Typischer Controller: Arduino UNO oder kompatibles Board.
- Netzwerk: W5100-Ethernet-Shield oder kompatibles Ethernet-/WLAN-Hardware-
  Shield.
- Benötigte Arduino-Bibliotheken: `SPI`, `Ethernet` und die mitgelieferte
  `ICMPPing`-Implementierung.
- Optional: SD-Karte für Logs. SD-Logging ist wegen des begrenzten Flash- und
  RAM-Budgets optional zu aktivieren.
- Netzwerkkonfiguration erfolgt über DHCP oder statische Werte für Board-IP,
  Gateway, Subnetz und DNS.
- Der Start-/Endbereich des Scans wird aus Subnetz oder manueller Konfiguration
  aufgebaut.
- Konfigurationen und Kennungspassdaten können im EEPROM liegen.
- EEPROM-Werte dürfen nicht ohne begrenzte Lebensdauer beziehungsweise klare
  Migration geändert werden.

Bei Hardwareänderungen sind Arduino-Flashgröße, SRAM-Verbrauch, Timeout,
Socket-Nutzung und EEPROM-Writes gemeinsam zu berücksichtigen.

## Entwicklungsregeln

- Bestehende C/C++-Bezeichner und die Arduino-kompatible, minimale Syntax
  beibehalten.
- Keine große Nutzung des Arduino-`String`-Typs für wiederholte oder
  langfristige Operationen; feste Puffer und Flash-Strings bevorzugen.
- Keine rekursiven Netzwerk-Retry-Funktionen. Wiederholungen iterativ und
  maximal begrenzt ausführen.
- DHCP mit `Ethernet.maintain()` erhalten und bei der erneuten Netzwerkkonfiguration
  aktualisierte lokale IP-, Gateway-, Subnetz- und DNS-Werte übernehmen.
- Pings und HTTP-Verbindungen benötigen feste Timeouts.
- Daten für fehlgeschlagene Serverübertragungen dürfen nicht still verloren
  gehen; mindestens das vorhandene Offline-/Retry-Verhalten berücksichtigen.
- Die aktuelle UNO/W5100-Verbindung verwendet unverschlüsseltes HTTP.
  Netzwerkpasswörter dürfen nicht in Geräte-Webseiten oder Logs ausgegeben
  werden; HTTP-Authentifizierung ist nur für vertrauenswürdige LANs geeignet.
- PHP-Endpunkte mit den bestehenden Namens-, POST- und JSON-Konventionen
  erweitern.
- Keine Zugangsdaten, privaten Datenbankwerte oder echte MAC-Adressen in
  Beispielkonfiguration, Tests oder Commits aufnehmen.
- `default_config.h` enthält Beispielwerte und darf keine produktiven
  Geheimnisse enthalten.

## Arbeiten an der Arduino-Seite

- Hauptdatei: `autarc_lan_user_stats/autarc_lan_user_stats.ino`
- Konfigurationsdatei: `autarc_lan_user_stats/default_config.h`
- Nach Änderungen an Scan oder Retry:
  - Start- und End-IP werden weiterhin korrekt hochgezählt.
  - Gateway, DNS und das Board selbst werden nicht als normale Endgeräte
    doppelt gezählt, sofern nicht explizit konfiguriert.
  - Ein Timeout darf den gesamten Scan nicht dauerhaft blockieren.
  - Erfolgreiche und fehlgeschlagene HTTP-Anfragen werden unterscheidbar
    behandelt.
- Bei asynchronem ICMP-Ping dessen Timeout, Retry-Anzahl und Statuswerte
  berücksichtigen.

## Arbeiten an der Server-Seite

- PHP-Dateien müssen auf der vorhandenen PHP-5-kompatiblen Basis beziehungsweise
  der real konfigurierten Laufzeit funktionieren.
- Bestehende SQL-Aufrufe und JSON-Payload-Felder nicht unkoordiniert ändern.
- Datenbankzugriffe mit vorbereiteten Statements durchführen.
- Neue oder geänderte Endpunkte kurz in `server/simon/03/index.php` und/oder
  der API-Dokumentation dokumentieren.
- Vendor-Lookups und externe Netzwerkanfragen dürfen den lokalen Endpunkt
  nicht ungebremst blockieren.

## Prüfung vor Commit oder PR

Ausführen, soweit das jeweilige Tool vorhanden ist:

- `git diff --check`
- PHP-Syntaxprüfung für geänderte PHP-Dateien, zum Beispiel:
  `php -l server/simon/03/index.php`
- Bestehende manuelle PHP-Tests in `server/simon/tests/`
- Arduino-Build über Arduino CLI oder eine vorhandene IDE, wenn Boardkern und
  Bibliotheken installiert sind

Kein Build- oder Testwerkzeug fälschlich als erfolgreich melden, wenn es nicht
ausgeführt oder nicht verfügbar war.
