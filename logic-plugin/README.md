# Wagita Splitter — Audio Unit voor Logic Pro

Mono erin, stereo eruit: het spectrum wordt in banden verdeeld die **om en om naar links en
rechts** gaan. Met de standaardinstelling (1 halve toon) gaat bijvoorbeeld A naar links,
A# naar rechts, B naar links, enzovoort.

Formaten: **AU** (Logic Pro, GarageBand, MainStage), **VST3** en een losse **Standalone**-app.

![Wagita Splitter](docs/screenshot.png)

## Bediening

| Bediening        | Bereik | Wat het doet |
|------------------|--------|--------------|
| **Stap-eenheid** | Halve tonen / Hz | *Halve tonen*: banden zijn muzikaal (even breed per noot, op elke hoogte). *Hz*: banden zijn een vast aantal Hz breed. |
| **GROF**         | 0 – 24 halve tonen, of 0 – 5000 Hz in stappen van 100 | De grote stappen. |
| **FIJN**         | +0 – 99 cent, of +0 – 99 Hz in stappen van 1 | De kleine stappen, die bij GROF worden opgeteld. |
| **BREEDTE**      | 0 – 100 % | 0 % = gewoon mono in beide kanten, 100 % = volledig gescheiden. |
| **L ⇄ R wisselen** | aan/uit | Wisselt welke banden links en welke rechts klinken. |
| **OUTPUT**       | −18 … +6 dB | Eindvolume. |

De stapgrootte is in Hz-modus in te stellen van **1 Hz tot 5000 Hz** (GROF + FIJN). Het
grote getal in het scherm laat de totale stap zien. De balk bovenin laat zien welke
frequenties naar links (goud) en welke naar rechts (blauw) gaan.

Alle knoppen zijn te automatiseren in Logic en worden met het project opgeslagen.
Dubbelklik op een knop zet hem terug naar de standaardwaarde.

## Goed om te weten over de techniek

- De splitsing gebeurt met een FFT (frequentieanalyse) met een resolutie van **~6 Hz**.
  Banden die smaller zijn dan dat kunnen niet gescheiden worden. Die gaan dan geleidelijk
  naar het midden in plaats van te kraken. In de praktijk:
  - Hz-modus: stappen vanaf ~15 Hz scheiden goed. Bij nog kleinere stappen (tot 1 Hz)
    schuift het geluid steeds meer naar het midden.
  - Halve-toonmodus, stap 1: scheidt goed vanaf ~200 Hz. Daaronder liggen de noten
    dichter dan 6 Hz bij elkaar. Je ziet dit ook in de balk: links onderin vervaagt hij.
- **Latency**: 8192 samples (~0,17 s bij 48 kHz). Logic compenseert dit automatisch
  bij afspelen. Bij live inspelen door de plug-in hoor je de vertraging wel.
- Op een **stereospoor** werkt hij ook: de ingang wordt dan eerst naar mono gemengd.
  Op een **monospoor** kies je in Logic de variant *Mono → Stereo*.
- De scheiding is gemeten op 45 tot 90 dB tussen links en rechts (zie `Tests/`).

## De plug-in krijgen (zonder zelf te compileren)

Logic Pro-plug-ins moeten op een Mac gebouwd worden. GitHub doet dat automatisch:

1. Ga in de repo naar **Actions → "Logic Pro plug-in (macOS build)"**.
2. Open de laatste groene run en download onderaan **WagitaSplitter-macOS**.
3. Volg `INSTALLEREN.txt` uit de zip.

De build draait eerst de DSP-tests en daarna Apple's `auval`-test. `auval` is dezelfde
validatie die Logic Pro doet bij het scannen.

## Zelf bouwen op een Mac

Vereist: Xcode (of de Command Line Tools) en CMake (`brew install cmake`).

```bash
cd logic-plugin
cmake -B build -DCMAKE_BUILD_TYPE=Release -DWAGITA_BUILD_TESTS=ON   # downloadt JUCE 8 automatisch
cmake --build build --config Release -j
./build/SplitterTests_artefacts/Release/SplitterTests            # DSP-tests
cp -R "build/WagitaSplitter_artefacts/Release/AU/Wagita Splitter.component" ~/Library/Audio/Plug-Ins/Components/
auval -v aufx Wgsp Wgta                                          # moet eindigen met "AU VALIDATION SUCCEEDED"
```

## Code

| Bestand | Inhoud |
|---------|--------|
| `Source/SpectralSplitter.h` | De kern: FFT, banden, links/rechts-verdeling |
| `Source/PluginProcessor.*`  | Parameters, mono/stereo-routing, latency |
| `Source/PluginEditor.*`     | Het scherm, in de huisstijl van www.wagita.com |
| `Resources/fonts/`          | Playfair Display en Open Sans (zelfde lettertypes als de site, SIL Open Font License) |
| `Tests/SplitterTests.cpp`   | Test met sinustonen: komt elke toon aan de juiste kant uit? |

Identiteit: fabrikantcode `Wgta`, plug-incode `Wgsp`, bundle-ID `com.wagita.splitter`.
Wijzig deze niet na het uitbrengen, anders herkent Logic bestaande projecten niet meer.

## Licentie en verspreiden

- **JUCE:** gratis onder de *Starter*-licentie (omzet < $50k per jaar) of onder AGPLv3.
- **Notarisatie:** de build is ad-hoc ondertekend. Dat is prima voor eigen gebruik. Om hem
  aan anderen te geven zonder het `xattr`-commando, is een Apple Developer-account
  ($99 per jaar) nodig.
