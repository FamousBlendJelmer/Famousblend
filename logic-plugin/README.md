# Famous Blend Warmth — Audio Unit voor Logic Pro

Een warme saturatie-plug-in in de huisstijl van Famous Blend.
Formaten: **AU** (Logic Pro, GarageBand, MainStage), **VST3** en een losse **Standalone**-app.

![Famous Blend Warmth](docs/screenshot.png)

## Wat doet hij?

```
in ─┬─ BODY (low shelf 150 Hz) ─ DRIVE: buis-saturatie (2× oversampled) ─ AIR (high shelf 7 kHz) ─┬─ MIX ─ OUTPUT
    └──────────────────────────── droog signaal (latency-gecompenseerd) ──────────────────────────┘
```

| Knop   | Bereik       | Effect |
|--------|--------------|--------|
| DRIVE  | 0 – 24 dB    | Asymmetrische tanh-curve → vooral even harmonischen, zoals een buis. Gedeeltelijke auto-gain. |
| BODY   | ±6 dB        | Laag vóór de saturatie: meer body = vollere, rondere vervorming. |
| AIR    | −9 … +6 dB   | Hoog ná de saturatie: links = zacht/vintage, rechts = glans. |
| MIX    | 0 – 100 %    | Parallelle saturatie. |
| OUTPUT | −18 … +6 dB  | Eindvolume. |

Alle parameters zijn automatiseerbaar in Logic en worden met je project opgeslagen.

## De plug-in krijgen (zonder zelf te compileren)

Logic Pro-plug-ins moeten op een Mac gebouwd worden. Dat doet GitHub automatisch:

1. Ga in de repo naar **Actions → "Logic Pro plug-in (macOS build)"**.
2. Open de laatste groene run en download onderaan **FamousBlendWarmth-macOS**.
3. Volg `INSTALLEREN.txt` in de zip (komt neer op: `.component` in
   `~/Library/Audio/Plug-Ins/Components` zetten en Logic herstarten).

De build draait ook Apple's `auval`-test — dezelfde validatie die Logic Pro doet
bij het scannen — dus een groene run betekent dat Logic hem accepteert.

## Zelf bouwen op een Mac

Vereist: Xcode (of de Command Line Tools) en CMake (`brew install cmake`).

```bash
cd logic-plugin
cmake -B build -DCMAKE_BUILD_TYPE=Release        # downloadt JUCE 8 automatisch
cmake --build build --config Release -j
cp -R "build/FamousBlendWarmth_artefacts/Release/AU/Famous Blend Warmth.component" ~/Library/Audio/Plug-Ins/Components/
auval -v aufx Fbwm Fmbl                          # moet eindigen met "AU VALIDATION SUCCEEDED"
```

## Code

| Bestand | Inhoud |
|---------|--------|
| `CMakeLists.txt` | Projectdefinitie (JUCE), plug-in-ID's, formaten |
| `Source/PluginProcessor.*` | De audiobewerking (DSP) en de parameters |
| `Source/PluginEditor.*` | Het scherm: knoppen en kleuren in de merkkleuren |
| `Resources/` | Logo (crème) dat in de plug-in getoond wordt |

Identiteit: fabrikantcode `Fmbl`, plug-incode `Fbwm`, bundle-ID `nl.famousblend.warmth`.
Wijzig deze niet na het uitbrengen, anders herkent Logic bestaande projecten niet meer.

## Om te weten vóór je hem verspreidt

- **Licentie JUCE:** JUCE 8 is gratis te gebruiken onder de *Starter*-licentie
  (omzet < $50k/jaar) of onder AGPLv3. Daarboven is een betaalde licentie nodig.
- **Notarisatie:** de build is ad-hoc ondertekend; prima voor eigen gebruik.
  Om hem aan anderen te geven zonder het `xattr`-commando, is een Apple Developer-account
  ($99/jaar) nodig voor signeren met Developer ID + notariseren.
